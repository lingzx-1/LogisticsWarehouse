#ifndef DASHBOARDDAO_H
#define DASHBOARDDAO_H

struct DashboardStats
{
    int productCount;
    int totalInventory;
    int lowStockCount;
    int todayLogCount;
};

class DashboardDAO
{
public:
    DashboardStats getStats();
};

#endif // DASHBOARDDAO_H
