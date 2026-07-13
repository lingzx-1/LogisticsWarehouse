#ifndef DASHBOARDWIDGET_H
#define DASHBOARDWIDGET_H

#include <QWidget>

class QLabel;
class QFrame;
class QIcon;
class QPushButton;
class QTableWidget;
class QToolButton;

class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);
    void refreshData();

signals:
    void lowStockClicked();

private:
    void setupUi();
    QFrame* createStatCard(const QString& title, QLabel* valueLabel, const QIcon& icon, bool warning = false);
    QFrame* createRiskPanel();
    QLabel* createTitleLabel(const QString& text);
    QLabel* createValueLabel();
    void refreshRecentLogs();

    QLabel* m_productCountLabel;
    QLabel* m_totalInventoryLabel;
    QLabel* m_lowStockCountLabel;
    QLabel* m_todayLogCountLabel;
    QFrame* m_lowStockCard = nullptr;
    QFrame* m_riskPanel = nullptr;
    QLabel* m_riskTitleLabel = nullptr;
    QLabel* m_riskDetailLabel = nullptr;
    QToolButton* m_riskCloseButton = nullptr;
    bool m_riskDismissed = false;
    QTableWidget* m_recentLogTable;
    QPushButton* m_refreshButton;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // DASHBOARDWIDGET_H
