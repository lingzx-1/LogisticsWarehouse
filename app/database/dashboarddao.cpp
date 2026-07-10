#include "dashboarddao.h"
#include "databasemanager.h"

#include <QSqlQuery>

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
