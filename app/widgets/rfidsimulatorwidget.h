#ifndef RFIDSIMULATORWIDGET_H
#define RFIDSIMULATORWIDGET_H

#include "../workers/rfidscanworker.h"

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QStringList>

class RfidSimulatorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RfidSimulatorWidget(QWidget *parent = nullptr);

signals:
    void inventoryChanged();

private:
    void setupUi();
    void generateScan();
    void confirmInbound();
    void confirmOutbound();

    RfidScanWorker* m_worker;

    QLabel* m_statusLabel;
    QLabel* m_tagLabel;
    QLabel* m_productLabel;
    QLabel* m_locationLabel;

    QPushButton* m_startButton;
    QPushButton* m_stopButton;
    QPushButton* m_manualButton;
    QPushButton* m_confirmInboundButton;
    QPushButton* m_confirmOutboundButton;

    QTimer* m_timer;
    QStringList m_tags;
    QStringList m_products;
    QStringList m_locations;

};

#endif // RFIDSIMULATORWIDGET_H
