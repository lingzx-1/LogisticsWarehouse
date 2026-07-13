#include "logdao.h"
#include "databasemanager.h"
#include "../services/usersession.h"

#include <QSqlQuery>
#include <QSqlError>

bool LogDAO::ensureSchema(QString* errorMessage)
{
    QSqlQuery columnQuery(DatabaseManager::instance().database());
    columnQuery.prepare("SHOW COLUMNS FROM logs LIKE 'operator_name'");

    if (!columnQuery.exec()) {
        if (errorMessage) {
            *errorMessage = columnQuery.lastError().text();
        }
        return false;
    }

    if (!columnQuery.next()) {
        QSqlQuery alterQuery(DatabaseManager::instance().database());
        if (!alterQuery.exec("ALTER TABLE logs ADD COLUMN operator_name VARCHAR(50) DEFAULT 'system' AFTER location")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    QSqlQuery beforeColumnQuery(DatabaseManager::instance().database());
    beforeColumnQuery.prepare("SHOW COLUMNS FROM logs LIKE 'before_quantity'");
    if (!beforeColumnQuery.exec()) {
        if (errorMessage) {
            *errorMessage = beforeColumnQuery.lastError().text();
        }
        return false;
    }

    if (!beforeColumnQuery.next()) {
        QSqlQuery alterQuery(DatabaseManager::instance().database());
        if (!alterQuery.exec("ALTER TABLE logs ADD COLUMN before_quantity INT DEFAULT 0 AFTER location")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    QSqlQuery afterColumnQuery(DatabaseManager::instance().database());
    afterColumnQuery.prepare("SHOW COLUMNS FROM logs LIKE 'after_quantity'");
    if (!afterColumnQuery.exec()) {
        if (errorMessage) {
            *errorMessage = afterColumnQuery.lastError().text();
        }
        return false;
    }

    if (!afterColumnQuery.next()) {
        QSqlQuery alterQuery(DatabaseManager::instance().database());
        if (!alterQuery.exec("ALTER TABLE logs ADD COLUMN after_quantity INT DEFAULT 0 AFTER before_quantity")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    QSqlQuery normalizeQuery(DatabaseManager::instance().database());
    normalizeQuery.exec("UPDATE logs SET action = 'RFID入库' WHERE action = '并发入库'");
    normalizeQuery.exec("UPDATE logs SET action = 'RFID出库' WHERE action = '并发出库'");

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QVector<LogItem> LogDAO::findAll()
{
    QVector<LogItem> logs;
    if (!ensureSchema()) {
        return logs;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT l.id, p.name, l.action, l.quantity, l.location, "
        "IFNULL(l.before_quantity, 0), IFNULL(l.after_quantity, 0), IFNULL(l.operator_name, 'system'), l.created_at "
        "FROM logs l "
        "JOIN products p ON l.product_id = p.id "
        "ORDER BY l.id ASC"
        );

    if (!query.exec()) {
        return logs;
    }

    while (query.next()) {
        LogItem item;
        item.id = query.value(0).toInt();
        item.productName = query.value(1).toString();
        item.action = query.value(2).toString();
        item.quantity = query.value(3).toInt();
        item.location = query.value(4).toString();
        item.beforeQuantity = query.value(5).toInt();
        item.afterQuantity = query.value(6).toInt();
        item.operatorName = query.value(7).toString();
        item.createdAt = query.value(8).toString();
        logs.append(item);
    }

    return logs;
}

bool LogDAO::addLogByProductName(const QString& productName,
                                 const QString& action,
                                 int quantity,
                                 const QString& location,
                                 QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    int afterQuantity = 0;
    QSqlQuery stockQuery(DatabaseManager::instance().database());
    stockQuery.prepare(
        "SELECT IFNULL(i.quantity, 0) "
        "FROM products p "
        "LEFT JOIN inventory i ON i.product_id = p.id AND i.location = :location "
        "WHERE p.name = :product_name "
        "LIMIT 1"
        );
    stockQuery.bindValue(":product_name", productName);
    stockQuery.bindValue(":location", location);
    if (stockQuery.exec() && stockQuery.next()) {
        afterQuantity = stockQuery.value(0).toInt();
    }

    int beforeQuantity = afterQuantity;
    if (action.contains("入库")) {
        beforeQuantity = afterQuantity - quantity;
    } else if (action.contains("出库")) {
        beforeQuantity = afterQuantity + quantity;
    }

    query.prepare(
        "INSERT INTO logs (product_id, action, quantity, location, before_quantity, after_quantity, operator_name) "
        "SELECT id, :action, :quantity, :location, :before_quantity, :after_quantity, :operator_name "
        "FROM products "
        "WHERE name = :product_name"
        );

    query.bindValue(":product_name", productName);
    query.bindValue(":action", action);
    query.bindValue(":quantity", quantity);
    query.bindValue(":location", location);
    query.bindValue(":before_quantity", beforeQuantity);
    query.bindValue(":after_quantity", afterQuantity);
    query.bindValue(":operator_name", UserSession::username());

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "日志写入失败，没有找到商品：" + productName;
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

QVector<LogItem> LogDAO::search(const QString& keyword,
                                const QString& action,
                                const QString& dateRange)
{
    QVector<LogItem> logs;
    if (!ensureSchema()) {
        return logs;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    QString sql =
        "SELECT l.id, p.name, l.action, l.quantity, l.location, "
        "IFNULL(l.before_quantity, 0), IFNULL(l.after_quantity, 0), IFNULL(l.operator_name, 'system'), l.created_at "
        "FROM logs l "
        "JOIN products p ON l.product_id = p.id "
        "WHERE 1 = 1 ";

    if (!keyword.isEmpty()) {
        sql += "AND (p.name LIKE :keyword OR l.location LIKE :keyword OR l.action LIKE :keyword OR l.operator_name LIKE :keyword) ";
    }

    if (!action.isEmpty()) {
        sql += "AND l.action = :action ";
    }

    if (dateRange == "今天") {
        sql += "AND DATE(l.created_at) = CURDATE() ";
    } else if (dateRange == "最近7天") {
        sql += "AND l.created_at >= DATE_SUB(NOW(), INTERVAL 7 DAY) ";
    } else if (dateRange == "最近30天") {
        sql += "AND l.created_at >= DATE_SUB(NOW(), INTERVAL 30 DAY) ";
    }

    sql += "ORDER BY l.id ASC";

    query.prepare(sql);

    if (!keyword.isEmpty()) {
        query.bindValue(":keyword", "%" + keyword + "%");
    }

    if (!action.isEmpty()) {
        query.bindValue(":action", action);
    }

    if (!query.exec()) {
        return logs;
    }

    while (query.next()) {
        LogItem item;
        item.id = query.value(0).toInt();
        item.productName = query.value(1).toString();
        item.action = query.value(2).toString();
        item.quantity = query.value(3).toInt();
        item.location = query.value(4).toString();
        item.beforeQuantity = query.value(5).toInt();
        item.afterQuantity = query.value(6).toInt();
        item.operatorName = query.value(7).toString();
        item.createdAt = query.value(8).toString();

        logs.append(item);
    }

    return logs;
}
