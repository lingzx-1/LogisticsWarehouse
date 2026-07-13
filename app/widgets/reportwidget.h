#ifndef REPORTWIDGET_H
#define REPORTWIDGET_H

#include "../database/reportdao.h"

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

class QComboBox;
class QGroupBox;

class ReportWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ReportWidget(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUi();
    QLabel* createValueLabel(const QString& objectName = QString());
    QLabel* createTitleLabel(const QString& text);
    QFrame* createSummaryCard(const QString& title,
                              QLabel* valueLabel,
                              const QString& hint,
                              const QString& accentColor,
                              bool warning = false);
    QTableWidget* createTable(const QString& firstColumnName);
    QGroupBox* createReportGroup(const QString& title, QTableWidget* table);
    void fillTable(QTableWidget* table,
                   const QList<ReportRow>& rows,
                   const QString& warningKeyword = QString());
    void exportReportCsv();
    ReportDAO::DateRange currentDateRange() const;
    QString currentRangeText() const;

    QLabel* m_productCountLabel = nullptr;
    QLabel* m_totalInventoryLabel = nullptr;
    QLabel* m_lowStockCountLabel = nullptr;
    QLabel* m_orderCountLabel = nullptr;
    QLabel* m_todayLogCountLabel = nullptr;
    QComboBox* m_timeRangeCombo = nullptr;
    QPushButton* m_refreshButton = nullptr;
    QPushButton* m_exportButton = nullptr;
    QTableWidget* m_categoryTable = nullptr;
    QTableWidget* m_inventoryWarningTable = nullptr;
    QTableWidget* m_orderStatusTable = nullptr;
    QTableWidget* m_logActionTable = nullptr;
};

#endif // REPORTWIDGET_H
