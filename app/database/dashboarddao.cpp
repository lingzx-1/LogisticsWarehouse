#include "dashboarddao.h"
#include "databasemanager.h"

#include <QSqlQuery>
#include <QVariant>

DashboardStats DashboardDAO::getStats()
{
    DashboardStats stats;
    stats.productCount = 0;
    stats.totalInventory = 0;
    stats.lowStockCount = 0;
    stats.todayLogCount = 0;

    QSqlQuery query(DatabaseManager::instance().database());

    if (query.exec("SELECT COUNT(*) FROM products") && query.next()) {
        stats.productCount = query.value(0).toInt();
    }

    if (query.exec("SELECT IFNULL(SUM(quantity), 0) FROM inventory") && query.next()) {
        stats.totalInventory = query.value(0).toInt();
    }

    if (query.exec(
            "SELECT COUNT(*) "
            "FROM inventory i "
            "JOIN products p ON i.product_id = p.id "
            "WHERE i.quantity <= p.safety_stock"
            ) && query.next()) {
        stats.lowStockCount = query.value(0).toInt();
    }

    if (query.exec(
            "SELECT COUNT(*) "
            "FROM logs "
            "WHERE DATE(created_at) = CURDATE()"
            ) && query.next()) {
        stats.todayLogCount = query.value(0).toInt();
    }

    return stats;
}

QVector<DashboardRecentLog> DashboardDAO::recentLogs(int limit)
{
    QVector<DashboardRecentLog> logs;

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT p.name, l.action, l.quantity, l.location, IFNULL(l.operator_name, 'system'), l.created_at "
        "FROM logs l "
        "JOIN products p ON l.product_id = p.id "
        "ORDER BY l.id DESC "
        "LIMIT :limit"
        );
    query.bindValue(":limit", limit);

    if (!query.exec()) {
        return logs;
    }

    while (query.next()) {
        DashboardRecentLog log;
        log.productName = query.value(0).toString();
        log.action = query.value(1).toString();
        log.quantity = query.value(2).toInt();
        log.location = query.value(3).toString();
        log.operatorName = query.value(4).toString();
        log.createdAt = query.value(5).toString();
        logs.append(log);
    }

    return logs;
}
