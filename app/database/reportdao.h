#ifndef REPORTDAO_H
#define REPORTDAO_H

#include <QList>
#include <QString>

struct ReportRow
{
    QString name;
    int value = 0;
};

struct ReportSummary
{
    int productCount = 0;
    int totalInventory = 0;
    int lowStockCount = 0;
    int normalStockCount = 0;
    int orderCount = 0;
    int todayLogCount = 0;
};

class ReportDAO
{
public:
    enum class DateRange
    {
        Today,
        ThisWeek,
        ThisMonth,
        All
    };

    ReportSummary summary();
    ReportSummary summary(DateRange range);
    QList<ReportRow> productCategoryStats();
    QList<ReportRow> inventoryWarningStats();
    QList<ReportRow> orderStatusStats(DateRange range = DateRange::All);
    QList<ReportRow> logActionStats(DateRange range = DateRange::All);
};

#endif // REPORTDAO_H
