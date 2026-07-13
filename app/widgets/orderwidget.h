#ifndef ORDERWIDGET_H
#define ORDERWIDGET_H

#include "../database/orderdao.h"

#include <QComboBox>
#include <QJsonObject>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

class QEvent;

class OrderWidget : public QWidget
{
    Q_OBJECT

public:
    explicit OrderWidget(QWidget *parent = nullptr);
    void refreshData();
    void setPermissionRole(const QString& role);

signals:
    void inventoryChanged();

private:
    void setupUi();
    void loadOrders();
    void refreshTable(const QList<OrderRecord>& orders);
    void refreshRowStyle(int row, bool hovered = false);
    void applyFilters();
    void showAddDialog();
    void createTrackingNo();
    void queryTrackingStatus();
    void showTrackingHistory();
    void processOrder();
    void previewWaybill();
    void exportCsv();
    bool ensureTrackingNo(OrderRecord* order, QString* errorMessage = nullptr);
    void showTrackingDialog(const OrderRecord& order, const QJsonObject& trackingResponse);
    OrderRecord selectedOrder() const;

    QLineEdit* m_searchEdit;
    QComboBox* m_statusCombo;
    QComboBox* m_typeCombo;
    QPushButton* m_addButton;
    QPushButton* m_createTrackingButton;
    QPushButton* m_queryStatusButton;
    QPushButton* m_trackingHistoryButton;
    QPushButton* m_processButton;
    QPushButton* m_previewWaybillButton;
    QPushButton* m_refreshButton;
    QPushButton* m_exportButton;
    QTableWidget* m_table;
    int m_hoveredRow = -1;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // ORDERWIDGET_H
