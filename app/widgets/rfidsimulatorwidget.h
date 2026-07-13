#ifndef RFIDSIMULATORWIDGET_H
#define RFIDSIMULATORWIDGET_H

#include "../workers/rfidscanworker.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QStringList>
#include <QSpinBox>
#include <QTableWidget>

class QSpinBox;

class RfidSimulatorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RfidSimulatorWidget(QWidget *parent = nullptr);
    void setPermissionRole(const QString& role);

signals:
    void inventoryChanged();

private:
    void setupUi();
    void generateScan();
    void confirmInbound();
    void confirmOutbound();
    void startInventoryTask(const QString& action);
    void updateScanResult(const QString& tag, const QString& product, const QString& location, const QString& status);
    void updateScanStatus(const QString& status, const QString& style);
    void updateActionStates();
    void appendRecord(const QString& action, const QString& result);
    void clearRecords();
    void exportRecords();

    RfidScanWorker* m_worker;

    QLabel* m_statusLabel;
    QLabel* m_tagLabel;
    QLabel* m_productLabel;
    QLabel* m_locationLabel;
    QLabel* m_quantityHintLabel;
    QLabel* m_emptyRecordLabel;
    QWidget* m_detailCard;

    QPushButton* m_startButton;
    QPushButton* m_stopButton;
    QPushButton* m_manualButton;
    QPushButton* m_confirmInboundButton;
    QPushButton* m_confirmOutboundButton;
    QPushButton* m_clearRecordButton;
    QPushButton* m_exportRecordButton;

    QTimer* m_timer;
    QStringList m_tags;
    QStringList m_products;
    QStringList m_locations;

    QSpinBox* m_quantitySpin;
    QTableWidget* m_recordTable;
    bool m_canOperate = true;
    bool m_hasScanResult = false;
    bool m_scanning = false;

};

#endif // RFIDSIMULATORWIDGET_H
