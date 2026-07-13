#include "orderdao.h"
#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

OrderRecord recordFromQuery(const QSqlQuery& query)
{
    OrderRecord order;
    order.id = query.value("id").toInt();
    order.orderNo = query.value("order_no").toString();
    order.productId = query.value("product_id").toInt();
    order.productName = query.value("product_name").toString();
    order.sku = query.value("sku").toString();
    order.orderType = query.value("order_type").toString();
    order.quantity = query.value("quantity").toInt();
    order.status = query.value("status").toString();
    order.trackingNo = query.value("tracking_no").toString();
    order.recipient = query.value("recipient").toString();
    order.address = query.value("address").toString();
    order.createdAt = query.value("created_at").toString();
    return order;
}

bool hasColumn(const QString& columnName, QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT COUNT(*) "
        "FROM INFORMATION_SCHEMA.COLUMNS "
        "WHERE TABLE_SCHEMA = DATABASE() "
        "AND TABLE_NAME = 'orders' "
        "AND COLUMN_NAME = :column_name"
        );
    query.bindValue(":column_name", columnName);

    if (!query.exec() || !query.next()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return query.value(0).toInt() > 0;
}

bool ensureOrderExtraColumns(QString* errorMessage)
{
    QSqlDatabase db = DatabaseManager::instance().database();

    QString columnError;
    if (!hasColumn("recipient", &columnError)) {
        if (!columnError.isEmpty()) {
            if (errorMessage) {
                *errorMessage = columnError;
            }
            return false;
        }

        QSqlQuery alterQuery(db);
        if (!alterQuery.exec("ALTER TABLE orders ADD COLUMN recipient VARCHAR(100) NULL AFTER tracking_no")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    if (!hasColumn("address", &columnError)) {
        if (!columnError.isEmpty()) {
            if (errorMessage) {
                *errorMessage = columnError;
            }
            return false;
        }

        QSqlQuery alterQuery(db);
        if (!alterQuery.exec("ALTER TABLE orders ADD COLUMN address VARCHAR(300) NULL AFTER recipient")) {
            if (errorMessage) {
                *errorMessage = alterQuery.lastError().text();
            }
            return false;
        }
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QString baseSelectSql()
{
    return
        "SELECT o.id, o.order_no, o.product_id, p.name AS product_name, "
        "p.sku, o.order_type, o.quantity, o.status, o.tracking_no, "
        "o.recipient, o.address, o.created_at "
        "FROM orders o "
        "JOIN products p ON o.product_id = p.id ";
}

}

QList<OrderRecord> OrderDAO::findAll(QString* errorMessage)
{
    QList<OrderRecord> orders;

    if (!ensureOrderExtraColumns(errorMessage)) {
        return orders;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(baseSelectSql() + "ORDER BY o.id ASC");

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return orders;
    }

    while (query.next()) {
        orders.append(recordFromQuery(query));
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return orders;
}

QList<OrderRecord> OrderDAO::search(const QString& keyword,
                                    const QString& status,
                                    QString* errorMessage)
{
    QList<OrderRecord> orders;

    if (!ensureOrderExtraColumns(errorMessage)) {
        return orders;
    }

    QString sql = baseSelectSql() + "WHERE 1 = 1 ";

    if (!keyword.isEmpty()) {
        sql += "AND (o.order_no LIKE :keyword OR p.name LIKE :keyword OR p.sku LIKE :keyword "
               "OR o.tracking_no LIKE :keyword OR o.recipient LIKE :keyword OR o.address LIKE :keyword) ";
    }

    if (!status.isEmpty()) {
        sql += "AND o.status = :status ";
    }

    sql += "ORDER BY o.id ASC";

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(sql);

    if (!keyword.isEmpty()) {
        query.bindValue(":keyword", "%" + keyword + "%");
    }

    if (!status.isEmpty()) {
        query.bindValue(":status", status);
    }

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return orders;
    }

    while (query.next()) {
        orders.append(recordFromQuery(query));
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return orders;
}

bool OrderDAO::insert(const OrderRecord& order, QString* errorMessage)
{
    if (!ensureOrderExtraColumns(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO orders (order_no, product_id, order_type, quantity, status, tracking_no, recipient, address) "
        "VALUES (:order_no, :product_id, :order_type, :quantity, :status, :tracking_no, :recipient, :address)"
        );

    query.bindValue(":order_no", order.orderNo);
    query.bindValue(":product_id", order.productId);
    query.bindValue(":order_type", order.orderType);
    query.bindValue(":quantity", order.quantity);
    query.bindValue(":status", order.status.isEmpty() ? "待处理" : order.status);
    query.bindValue(":tracking_no", order.trackingNo);
    query.bindValue(":recipient", order.recipient);
    query.bindValue(":address", order.address);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}

bool OrderDAO::updateLogistics(int id,
                               const QString& status,
                               const QString& trackingNo,
                               QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "UPDATE orders SET status = :status, tracking_no = :tracking_no "
        "WHERE id = :id"
        );

    query.bindValue(":status", status);
    query.bindValue(":tracking_no", trackingNo);
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }

    return true;
}
