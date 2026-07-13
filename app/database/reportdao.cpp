#include "reportdao.h"
#include "databasemanager.h"

#include <QSqlQuery>
#include <QString>

namespace {

QString dateCondition(const QString& fieldName, ReportDAO::DateRange range)
{
    switch (range) {
    case ReportDAO::DateRange::Today:
        return QString("DATE(%1) = CURDATE()").arg(fieldName);
    case ReportDAO::DateRange::ThisWeek:
        return QString("%1 >= DATE_SUB(NOW(), INTERVAL 7 DAY)").arg(fieldName);
    case ReportDAO::DateRange::ThisMonth:
        return QString("%1 >= DATE_SUB(NOW(), INTERVAL 30 DAY)").arg(fieldName);
    case ReportDAO::DateRange::All:
        break;
    }

    return QString();
}

QList<ReportRow> rowsFromQuery(QSqlQuery& query)
{
    QList<ReportRow> rows;

    while (query.next()) {
        ReportRow row;
        row.name = query.value(0).toString().trimmed();
        row.value = query.value(1).toInt();
        if (row.name.isEmpty() || row.value < 0) {
            continue;
        }
        rows.append(row);
    }

    return rows;
}

int scalarInt(const QString& sql)
{
    QSqlQuery query(DatabaseManager::instance().database());

    if (query.exec(sql) && query.next()) {
        return query.value(0).toInt();
    }

    return 0;
}

} // namespace

ReportSummary ReportDAO::summary()
{
    return summary(DateRange::Today);
}

ReportSummary ReportDAO::summary(DateRange range)
{
    ReportSummary data;
    data.productCount = scalarInt("SELECT COUNT(*) FROM products");
    data.totalInventory = scalarInt("SELECT IFNULL(SUM(quantity), 0) FROM inventory");
    data.lowStockCount = scalarInt(
        "SELECT COUNT(*) "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE i.quantity <= p.safety_stock"
        );
    data.normalStockCount = scalarInt(
        "SELECT COUNT(*) "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE i.quantity > p.safety_stock"
        );

    const QString orderCondition = dateCondition("created_at", range);
    data.orderCount = scalarInt(orderCondition.isEmpty()
                                    ? "SELECT COUNT(*) FROM orders"
                                    : "SELECT COUNT(*) FROM orders WHERE " + orderCondition);

    const QString logCondition = dateCondition("created_at", range);
    data.todayLogCount = scalarInt(logCondition.isEmpty()
                                       ? "SELECT COUNT(*) FROM logs"
                                       : "SELECT COUNT(*) FROM logs WHERE " + logCondition);
    return data;
}

QList<ReportRow> ReportDAO::productCategoryStats()
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.exec(
        "SELECT IFNULL(NULLIF(TRIM(category), ''), '未分类') AS category_name, COUNT(*) "
        "FROM products "
        "WHERE category IS NULL OR TRIM(category) <> '' "
        "GROUP BY category_name "
        "HAVING COUNT(*) > 0 "
        "ORDER BY COUNT(*) DESC, category_name ASC"
        );
    return rowsFromQuery(query);
}

QList<ReportRow> ReportDAO::inventoryWarningStats()
{
    QSqlQuery query(DatabaseManager::instance().database());
    query.exec(
        "SELECT '低库存', COUNT(*) "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE i.quantity <= p.safety_stock "
        "UNION ALL "
        "SELECT '正常库存', COUNT(*) "
        "FROM inventory i "
        "JOIN products p ON i.product_id = p.id "
        "WHERE i.quantity > p.safety_stock"
        );
    return rowsFromQuery(query);
}

QList<ReportRow> ReportDAO::orderStatusStats(DateRange range)
{
    QSqlQuery query(DatabaseManager::instance().database());
    QString sql =
        "SELECT IFNULL(NULLIF(TRIM(status), ''), '未知状态') AS order_status, COUNT(*) "
        "FROM orders ";

    const QString condition = dateCondition("created_at", range);
    if (!condition.isEmpty()) {
        sql += "WHERE " + condition + " ";
    }

    sql += "GROUP BY order_status "
           "HAVING COUNT(*) > 0 "
           "ORDER BY COUNT(*) DESC, order_status ASC";
    query.exec(sql);
    return rowsFromQuery(query);
}

QList<ReportRow> ReportDAO::logActionStats(DateRange range)
{
    QSqlQuery query(DatabaseManager::instance().database());
    QString sql =
        "SELECT IFNULL(NULLIF(TRIM(action), ''), '未知操作') AS action_name, COUNT(*) "
        "FROM logs ";

    const QString condition = dateCondition("created_at", range);
    if (!condition.isEmpty()) {
        sql += "WHERE " + condition + " ";
    }

    sql += "GROUP BY action_name "
           "HAVING COUNT(*) > 0 "
           "ORDER BY COUNT(*) DESC, action_name ASC";
    query.exec(sql);
    return rowsFromQuery(query);
}
