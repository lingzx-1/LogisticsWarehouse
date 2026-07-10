#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>

class QLabel;
class QPushButton;

class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUi();
    QLabel* createTitleLabel(const QString& text);
    QLabel* createValueLabel();

    QLabel* m_productCountLabel;
    QLabel* m_totalInventoryLabel;
    QLabel* m_lowStockCountLabel;
    QLabel* m_todayLogCountLabel;
    QPushButton* m_refreshButton;
};

#endif // DASHBOARDWIDGET_H
