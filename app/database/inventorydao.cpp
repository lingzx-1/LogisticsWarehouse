#include "inventorydao.h"
#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>

QVector<InventoryItem> InventoryDAO::findAll()
{
    QVector<InventoryItem> items;

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT i.id, i.product_id, p.name, p.sku, p.category, "
        "i.location, i.quantity, p.safety_stock "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "ORDER BY i.id DESC"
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

        items.append(item);
    }

    return items;
}

QVector<InventoryItem> InventoryDAO::search(const QString& keyword)
{
    QVector<InventoryItem> items;

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT i.id, i.product_id, p.name, p.sku, p.category, "
        "i.location, i.quantity, p.safety_stock "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE p.name LIKE :keyword "
        "OR p.sku LIKE :keyword "
        "OR i.location LIKE :keyword "
        "ORDER BY i.id DESC"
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

        items.append(item);
    }

    return items;
}

bool InventoryDAO::inboundByProductName(const QString& productName,
                                        const QString& location,
                                        int quantity,
                                        QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "INSERT INTO inventory (product_id, location, quantity) "
        "SELECT id, :location, :quantity FROM products WHERE name = :product_name "
        "ON DUPLICATE KEY UPDATE quantity = quantity + VALUES(quantity)"
        );

    query.bindValue(":location", location);
    query.bindValue(":quantity", quantity);
    query.bindValue(":product_name", productName);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "没有找到对应商品：" + productName;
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
    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "UPDATE inventory i "
        "JOIN products p ON i.product_id = p.id "
        "SET i.quantity = i.quantity - :quantity "
        "WHERE p.name = :product_name "
        "AND i.location = :location "
        "AND i.quantity >= :quantity"
        );

    query.bindValue(":product_name", productName);
    query.bindValue(":location", location);
    query.bindValue(":quantity", quantity);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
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
