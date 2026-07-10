#include "rfidsimulatorwidget.h"
#include "../database/inventorydao.h"
#include "../database/logdao.h"

#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QRandomGenerator>

RfidSimulatorWidget::RfidSimulatorWidget(QWidget *parent)
    : QWidget(parent)
{


    m_tags = {
        "8A-F2-3C-01",
        "8A-F2-3C-02",
        "8A-F2-3C-03",
        "9B-A1-6D-11",
        "9B-A1-6D-12",
        "7C-E5-2F-21"
    };

    m_products = {
        "笔记本电脑",
        "无线鼠标",
        "机械键盘",
        "显示器",
        "扫描枪",
        "RFID读写器"
    };

    m_locations = {
        "A-01-01",
        "A-01-02",
        "A-02-01",
        "A-02-02",
        "B-01-01",
        "C-01-01"
    };

    setupUi();

    m_worker = new RfidScanWorker(this);

    connect(m_worker, &RfidScanWorker::scanGenerated,
            this, [this](const QString& tag, const QString& product, const QString& location) {
                m_tagLabel->setText("标签：" + tag);
                m_productLabel->setText("商品：" + product);
                m_locationLabel->setText("库位：" + location);
            });





}

void RfidSimulatorWidget::setupUi()
{
    m_statusLabel = new QLabel("状态：未开始扫描", this);
    m_tagLabel = new QLabel("标签：-", this);
    m_productLabel = new QLabel("商品：-", this);
    m_locationLabel = new QLabel("库位：-", this);


    auto* infoBox = new QGroupBox("最近一次扫描", this);
    auto* infoLayout = new QVBoxLayout(infoBox);
    infoLayout->addWidget(m_statusLabel);
    infoLayout->addWidget(m_tagLabel);
    infoLayout->addWidget(m_productLabel);
    infoLayout->addWidget(m_locationLabel);

    m_startButton = new QPushButton("开始扫描", this);
    m_stopButton = new QPushButton("停止扫描", this);
    m_manualButton = new QPushButton("手动生成", this);
    m_confirmInboundButton = new QPushButton("确认入库", this);
    m_confirmOutboundButton = new QPushButton("确认出库", this);


    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(m_startButton);
    buttonLayout->addWidget(m_stopButton);
    buttonLayout->addWidget(m_manualButton);
    buttonLayout->addWidget(m_confirmInboundButton);
    buttonLayout->addWidget(m_confirmOutboundButton);
    buttonLayout->addStretch();

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(infoBox);
    mainLayout->addLayout(buttonLayout);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(m_startButton, &QPushButton::clicked, this, [this]() {
        if (!m_worker->isRunning()) {
            m_statusLabel->setText("状态：工作线程扫描中，每 2 秒生成一次");
            m_worker->start();
        }
    });

    connect(m_stopButton, &QPushButton::clicked, this, [this]() {
        if (m_worker->isRunning()) {
            m_worker->stop();
            m_worker->wait();
        }

        m_statusLabel->setText("状态：已停止扫描");
    });

    connect(m_manualButton, &QPushButton::clicked, this, [this]() {
        generateScan();
    });

    connect(m_confirmInboundButton, &QPushButton::clicked, this, [this]() {
        confirmInbound();
    });

    connect(m_confirmOutboundButton, &QPushButton::clicked, this, [this]() {
        confirmOutbound();
    });
}

void RfidSimulatorWidget::generateScan()
{
    int tagIndex = QRandomGenerator::global()->bounded(m_tags.size());
    int productIndex = QRandomGenerator::global()->bounded(m_products.size());
    int locationIndex = QRandomGenerator::global()->bounded(m_locations.size());

    m_tagLabel->setText("标签：" + m_tags.at(tagIndex));
    m_productLabel->setText("商品：" + m_products.at(productIndex));
    m_locationLabel->setText("库位：" + m_locations.at(locationIndex));
}

void RfidSimulatorWidget::confirmInbound()
{
    if (m_worker->isRunning()) {
        m_worker->stop();
        m_worker->wait();
    }

    m_statusLabel->setText("状态：已停止扫描，正在确认入库");

    QString productName = m_productLabel->text();
    QString location = m_locationLabel->text();

    productName.remove("商品：");
    location.remove("库位：");

    productName = productName.trimmed();
    location = location.trimmed();

    if (productName == "-" || location == "-") {
        QMessageBox::warning(this, "入库失败", "请先生成一次 RFID 扫描结果");
        return;
    }

    InventoryDAO dao;
    QString error;

    if (!dao.inboundByProductName(productName, location, 1, &error)) {
        QMessageBox::warning(this, "入库失败", error);
        return;
    }

    LogDAO logDao;
    QString logError;

    if (!logDao.addLogByProductName(productName, "RFID入库", 1, location, &logError)) {
        QMessageBox::warning(this, "日志写入失败", logError);
        return;
    }

    emit inventoryChanged();


    QMessageBox::information(this, "入库成功",
                             QString("%1 已入库到 %2，数量 +1")
                                 .arg(productName, location));
}

void RfidSimulatorWidget::confirmOutbound()
{
    if (m_worker->isRunning()) {
        m_worker->stop();
        m_worker->wait();
    }

    m_statusLabel->setText("状态：已停止扫描，正在确认出库");

    QString productName = m_productLabel->text();
    QString location = m_locationLabel->text();

    productName.remove("商品：");
    location.remove("库位：");

    productName = productName.trimmed();
    location = location.trimmed();

    if (productName == "-" || location == "-") {
        QMessageBox::warning(this, "出库失败", "请先生成一次 RFID 扫描结果");
        return;
    }

    InventoryDAO dao;
    QString error;

    if (!dao.outboundByProductName(productName, location, 1, &error)) {
        QMessageBox::warning(this, "出库失败", error);
        return;
    }

    LogDAO logDao;
    QString logError;

    if (!logDao.addLogByProductName(productName, "RFID出库", 1, location, &logError)) {
        QMessageBox::warning(this, "日志写入失败", logError);
        return;
    }

    emit inventoryChanged();

    QMessageBox::information(this, "出库成功",
                             QString("%1 已从 %2 出库，数量 -1")
                                 .arg(productName, location));
}
