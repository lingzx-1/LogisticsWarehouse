#include "inventorytaskworker.h"
#include "../services/appconfig.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QThread>
#include <QUuid>

InventoryTaskWorker::InventoryTaskWorker(const QString& action,
                                         const QString& productName,
                                         const QString& location,
                                         int quantity,
                                         const QString& operatorName)
    : m_action(action)
    , m_productName(productName)
    , m_location(location)
    , m_quantity(quantity)
    , m_operatorName(operatorName.trimmed().isEmpty() ? "system" : operatorName.trimmed())
{
    setAutoDelete(true);
}

void InventoryTaskWorker::run()
{
    const QString connectionName = "inventory_task_" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    QString message;
    bool success = false;

    {
        const DatabaseConfig dbConfig = AppConfig::database();
        QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL", connectionName);
        db.setHostName(dbConfig.host);
        db.setPort(dbConfig.port);
        db.setDatabaseName(dbConfig.databaseName);
        db.setUserName(dbConfig.user);
        db.setPassword(dbConfig.password);

        if (!db.open()) {
            message = "线程数据库连接失败：" + db.lastError().text();
        } else if (!db.transaction()) {
            message = "线程事务开启失败：" + db.lastError().text();
        } else {
            QSqlQuery inventoryQuery(db);
            bool inventoryOk = false;
            int beforeQuantity = 0;

            QSqlQuery beforeQuery(db);
            beforeQuery.prepare(
                "SELECT IFNULL(i.quantity, 0) "
                "FROM products p "
                "LEFT JOIN inventory i ON i.product_id = p.id AND i.location = :location "
                "WHERE p.name = :product_name "
                "LIMIT 1"
                );
            beforeQuery.bindValue(":product_name", m_productName);
            beforeQuery.bindValue(":location", m_location);
            if (beforeQuery.exec() && beforeQuery.next()) {
                beforeQuantity = beforeQuery.value(0).toInt();
            }

            if (m_action == "入库") {
                inventoryQuery.prepare(
                    "INSERT INTO inventory (product_id, location, quantity) "
                    "SELECT id, :location, :quantity FROM products "
                    "WHERE name = :product_name AND status = '启用' AND :quantity <= 100 "
                    "ON DUPLICATE KEY UPDATE quantity = "
                    "CASE WHEN quantity + VALUES(quantity) <= capacity THEN quantity + VALUES(quantity) ELSE quantity END"
                    );
                inventoryQuery.bindValue(":location", m_location);
                inventoryQuery.bindValue(":quantity", m_quantity);
                inventoryQuery.bindValue(":product_name", m_productName);
                inventoryOk = inventoryQuery.exec() && inventoryQuery.numRowsAffected() > 0;
                if (!inventoryOk) {
                    message = inventoryQuery.lastError().text().isEmpty()
                                  ? "入库失败：没有找到商品 " + m_productName
                                  : inventoryQuery.lastError().text();
                }
            } else {
                inventoryQuery.prepare(
                    "UPDATE inventory i "
                    "JOIN products p ON i.product_id = p.id "
                    "SET i.quantity = i.quantity - :quantity "
                    "WHERE p.name = :product_name "
                    "AND p.status = '启用' "
                    "AND i.location = :location "
                    "AND i.quantity >= :quantity"
                    );
                inventoryQuery.bindValue(":product_name", m_productName);
                inventoryQuery.bindValue(":location", m_location);
                inventoryQuery.bindValue(":quantity", m_quantity);
                inventoryOk = inventoryQuery.exec() && inventoryQuery.numRowsAffected() > 0;
                if (!inventoryOk) {
                    message = inventoryQuery.lastError().text().isEmpty()
                                  ? "出库失败：库存记录不存在或数量不足"
                                  : inventoryQuery.lastError().text();
                }
            }

            if (inventoryOk) {
                const int afterQuantity = m_action == "入库"
                                              ? beforeQuantity + m_quantity
                                              : beforeQuantity - m_quantity;
                QSqlQuery logQuery(db);
                logQuery.prepare(
                    "INSERT INTO logs (product_id, action, quantity, location, before_quantity, after_quantity, operator_name) "
                    "SELECT id, :action, :quantity, :location, :before_quantity, :after_quantity, :operator_name "
                    "FROM products "
                    "WHERE name = :product_name"
                    );
                logQuery.bindValue(":product_name", m_productName);
                logQuery.bindValue(":action", "RFID" + m_action);
                logQuery.bindValue(":quantity", m_quantity);
                logQuery.bindValue(":location", m_location);
                logQuery.bindValue(":before_quantity", beforeQuantity);
                logQuery.bindValue(":after_quantity", afterQuantity);
                logQuery.bindValue(":operator_name", m_operatorName);

                if (!logQuery.exec() || logQuery.numRowsAffected() == 0) {
                    message = logQuery.lastError().text().isEmpty()
                                  ? "日志写入失败：没有找到商品 " + m_productName
                                  : logQuery.lastError().text();
                } else if (!db.commit()) {
                    message = "线程事务提交失败：" + db.lastError().text();
                } else {
                    success = true;
                    message = QString("线程 %1 完成%2：%3 / %4 / 数量 %5")
                                  .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()))
                                  .arg(m_action, m_productName, m_location)
                                  .arg(m_quantity);
                }
            }

            if (!success) {
                db.rollback();
            }
        }

        db.close();
    }

    QSqlDatabase::removeDatabase(connectionName);

    emit taskFinished(success, m_action, m_productName, m_location, m_quantity, message);
}
