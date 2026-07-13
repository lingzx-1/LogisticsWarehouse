#include "inventorydao.h"
#include "databasemanager.h"
#include "dberror.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

bool InventoryDAO::ensureSchema(QString* errorMessage)
{
    QSqlQuery columnQuery(DatabaseManager::instance().database());
    columnQuery.prepare("SHOW COLUMNS FROM inventory LIKE 'capacity'");

    if (!columnQuery.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(columnQuery.lastError().text());
        }
        return false;
    }

    if (!columnQuery.next()) {
        QSqlQuery alterQuery(DatabaseManager::instance().database());
        if (!alterQuery.exec("ALTER TABLE inventory ADD COLUMN capacity INT NOT NULL DEFAULT 100 AFTER quantity")) {
            if (errorMessage) {
                *errorMessage = DbError::friendly(alterQuery.lastError().text());
            }
            return false;
        }
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QVector<InventoryItem> InventoryDAO::findAll()
{
    QVector<InventoryItem> items;

    if (!ensureSchema()) {
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT i.id, i.product_id, p.name, p.sku, p.category, "
        "i.location, i.quantity, p.safety_stock, i.capacity "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "ORDER BY i.id ASC"
        );

    if (!query.exec()) {
        return items;
    }

    while (query.next()) {
        InventoryItem item;
        item.id = query.value(0).toInt();
        item.productId = query.value(1).toInt();
        item.productName = query.value(2).toString();
        item.sku = query.value(3).toString();
        item.category = query.value(4).toString();
        item.location = query.value(5).toString();
        item.quantity = query.value(6).toInt();
        item.safetyStock = query.value(7).toInt();
        item.capacity = query.value(8).toInt();

        items.append(item);
    }

    return items;
}

QVector<InventoryItem> InventoryDAO::search(const QString& keyword)
{
    QVector<InventoryItem> items;

    if (!ensureSchema()) {
        return items;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT i.id, i.product_id, p.name, p.sku, p.category, "
        "i.location, i.quantity, p.safety_stock, i.capacity "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE p.name LIKE :keyword "
        "OR p.sku LIKE :keyword "
        "OR i.location LIKE :keyword "
        "ORDER BY i.id ASC"
        );

    query.bindValue(":keyword", "%" + keyword + "%");

    if (!query.exec()) {
        return items;
    }

    while (query.next()) {
        InventoryItem item;
        item.id = query.value(0).toInt();
        item.productId = query.value(1).toInt();
        item.productName = query.value(2).toString();
        item.sku = query.value(3).toString();
        item.category = query.value(4).toString();
        item.location = query.value(5).toString();
        item.quantity = query.value(6).toInt();
        item.safetyStock = query.value(7).toInt();
        item.capacity = query.value(8).toInt();

        items.append(item);
    }

    return items;
}

bool InventoryDAO::inboundByProductName(const QString& productName,
                                        const QString& location,
                                        int quantity,
                                        QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "INSERT INTO inventory (product_id, location, quantity) "
        "SELECT id, :location, :quantity FROM products "
        "WHERE name = :product_name AND status = '启用' AND :quantity <= 100 "
        "ON DUPLICATE KEY UPDATE quantity = "
        "CASE WHEN quantity + VALUES(quantity) <= capacity THEN quantity + VALUES(quantity) ELSE quantity END"
        );

    query.bindValue(":location", location);
    query.bindValue(":quantity", quantity);
    query.bindValue(":product_name", productName);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "入库失败：商品不存在、已停用，或入库后会超过库位容量";
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

bool InventoryDAO::outboundByProductName(const QString& productName,
                                         const QString& location,
                                         int quantity,
                                         QString* errorMessage)
{
    if (!ensureSchema(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "UPDATE inventory i "
        "JOIN products p ON i.product_id = p.id "
        "SET i.quantity = i.quantity - :quantity "
        "WHERE p.name = :product_name "
        "AND p.status = '启用' "
        "AND i.location = :location "
        "AND i.quantity >= :quantity"
        );

    query.bindValue(":product_name", productName);
    query.bindValue(":location", location);
    query.bindValue(":quantity", quantity);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "出库失败：没有找到库存记录，或库存数量不足";
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}
