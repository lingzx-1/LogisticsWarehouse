#include "logdao.h"
#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>

QVector<LogItem> LogDAO::findAll()
{
    QVector<LogItem> logs;

    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "SELECT l.id, p.name, l.action, l.quantity, l.location, l.created_at "
        "FROM logs l "
        "JOIN products p ON l.product_id = p.id "
        "ORDER BY l.id DESC"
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
        item.createdAt = query.value(5).toString();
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
    QSqlQuery query(DatabaseManager::instance().database());

    query.prepare(
        "INSERT INTO logs (product_id, action, quantity, location) "
        "SELECT id, :action, :quantity, :location "
        "FROM products "
        "WHERE name = :product_name"
        );

    query.bindValue(":product_name", productName);
    query.bindValue(":action", action);
    query.bindValue(":quantity", quantity);
    query.bindValue(":location", location);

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

    QSqlQuery query(DatabaseManager::instance().database());

    QString sql =
        "SELECT l.id, p.name, l.action, l.quantity, l.location, l.created_at "
        "FROM logs l "
        "JOIN products p ON l.product_id = p.id "
        "WHERE 1 = 1 ";

    if (!keyword.isEmpty()) {
        sql += "AND (p.name LIKE :keyword OR l.location LIKE :keyword OR l.action LIKE :keyword) ";
    }

    if (!action.isEmpty()) {
        sql += "AND l.action = :action ";
    }

    sql += "ORDER BY l.id DESC";

    query.prepare(sql);

    if (!keyword.isEmpty()) {
        query.bindValue(":keyword", "%" + keyword + "%");
    }

    if (!action.isEmpty()) {
        query.bindValue(":action", action);
    }

    if (dateRange == "今天") {
        sql += "AND DATE(l.created_at) = CURDATE() ";
    } else if (dateRange == "最近7天") {
        sql += "AND l.created_at >= DATE_SUB(NOW(), INTERVAL 7 DAY) ";
    } else if (dateRange == "最近30天") {
        sql += "AND l.created_at >= DATE_SUB(NOW(), INTERVAL 30 DAY) ";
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
        item.createdAt = query.value(5).toString();

        logs.append(item);
    }

    return logs;
}
