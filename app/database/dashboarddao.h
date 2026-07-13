#ifndef DASHBOARDDAO_H
#define DASHBOARDDAO_H

#include <QString>
#include <QVector>

struct DashboardStats
{
    int productCount;
    int totalInventory;
    int lowStockCount;
    int todayLogCount;
};

struct DashboardRecentLog
{
    QString productName;
    QString action;
    int quantity = 0;
    QString location;
    QString operatorName;
    QString createdAt;
};

class DashboardDAO
{
public:
    DashboardStats getStats();
    QVector<DashboardRecentLog> recentLogs(int limit = 8);
};

#endif // DASHBOARDDAO_H
