#include "rfidsimulatorwidget.h"
#include "../workers/inventorytaskworker.h"
#include "../services/usersession.h"

#include <QThreadPool>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QGridLayout>
#include <QDateTime>
#include <QHeaderView>
#include <QRandomGenerator>
#include <QSpinBox>
#include <QLabel>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>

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
                updateScanResult(tag, product, location, "扫描中");
                appendRecord("自动扫描", "已读取");
            });





}

void RfidSimulatorWidget::setPermissionRole(const QString& role)
{
    const bool canOperate = role == "管理员" || role == "仓库操作员";
    const QString tip = "当前角色不能执行RFID出入库操作";

    m_canOperate = canOperate;
    updateActionStates();

    m_startButton->setToolTip(canOperate ? QString() : tip);
    m_stopButton->setToolTip(canOperate ? QString() : tip);
    m_manualButton->setToolTip(canOperate ? QString() : tip);
    m_confirmInboundButton->setToolTip(canOperate ? QString() : tip);
    m_confirmOutboundButton->setToolTip(canOperate ? QString() : tip);
}

void RfidSimulatorWidget::setupUi()
{
    setObjectName("rfidRoot");
    setStyleSheet(
        "QWidget#rfidRoot { background: #f8fafc; }"
        "QLabel#pageTitle { color: #0f172a; font-size: 18px; font-weight: 900; }"
        "QLabel#pageSubtitle { color: #64748b; font-size: 12px; }"
        "QLabel#sectionTitle { color: #1e293b; font-size: 14px; font-weight: 900; }"
        "QLabel#sectionHint { color: #94a3b8; font-size: 12px; }"
        "QWidget#statusBanner { background: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }"
        "QWidget#detailCard, QWidget#operationCard, QWidget#recordCard { background: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }"
        "QFrame#splitLine { background: #e2e8f0; border: none; min-width: 1px; max-width: 1px; }"
        "QLabel#fieldName { color: #64748b; font-weight: 700; }"
        "QLabel#fieldValue { color: #94a3b8; font-size: 13px; font-weight: 800; padding: 5px 9px; border: 1px dashed #cbd5e1; border-radius: 8px; background: #f8fafc; }"
        "QLabel#fieldValue[hasData='true'] { color: #1e293b; border: 1px solid #dbeafe; background: #eff6ff; }"
        "QLabel#statusBadge { min-height: 24px; padding: 2px 12px; border-radius: 12px; font-weight: 900; }"
        "QLabel#quantityHint { color: #94a3b8; font-size: 12px; }"
        "QLabel#emptyRecord { color: #64748b; font-size: 13px; padding: 18px 0; background: #f8fafc; border: 1px dashed #cbd5e1; border-radius: 10px; }"
        "QWidget#controlGroup, QWidget#quantityGroup, QWidget#confirmGroup { background: #f8fafc; border: 1px solid #e2e8f0; border-radius: 10px; }"
        "QSpinBox { min-height: 32px; min-width: 92px; padding: 3px 7px; border: 1px solid #cbd5e1; border-radius: 8px; background: #ffffff; color: #1e293b; font-weight: 800; }"
        "QSpinBox:hover { border-color: #93c5fd; }"
        "QSpinBox:focus { border-color: #2563eb; }"
        "QPushButton { min-height: 32px; min-width: 82px; padding: 4px 10px; border-radius: 8px; font-weight: 800; }"
        "QPushButton#primaryButton { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton { color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#dangerButton { color: #dc2626; background: #ffffff; border: 1px solid #fecaca; }"
        "QPushButton#dangerButton:hover { background: #fef2f2; border-color: #f87171; }"
        "QPushButton#successButton { color: #ffffff; background: #16a34a; border: 1px solid #16a34a; }"
        "QPushButton#successButton:hover { background: #15803d; border-color: #15803d; }"
        "QPushButton#warningButton { color: #ffffff; background: #ea580c; border: 1px solid #ea580c; }"
        "QPushButton#warningButton:hover { background: #c2410c; border-color: #c2410c; }"
        "QPushButton#linkButton { min-width: 60px; min-height: 28px; padding: 3px 9px; color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#linkButton:hover { color: #2563eb; border-color: #93c5fd; background: #eff6ff; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; border-color: #e2e8f0; }"
        "QTableWidget#recordTable { border: 1px solid #e2e8f0; border-radius: 10px; background: #ffffff; alternate-background-color: #f8fafc; selection-background-color: #dbeafe; selection-color: #1e293b; gridline-color: #eef2f7; }"
        "QTableWidget#recordTable::item { padding: 6px 8px; border: none; }"
        "QHeaderView::section { padding: 7px 8px; border: none; border-right: 1px solid #dbeafe; background: #eff6ff; color: #1e293b; font-weight: 800; }"
        );

    m_statusLabel = new QLabel("未开始扫描", this);
    m_statusLabel->setObjectName("statusBadge");
    m_tagLabel = new QLabel("无", this);
    m_productLabel = new QLabel("无", this);
    m_locationLabel = new QLabel("无", this);
    m_tagLabel->setObjectName("fieldValue");
    m_productLabel->setObjectName("fieldValue");
    m_locationLabel->setObjectName("fieldValue");
    for (QLabel* label : {m_tagLabel, m_productLabel, m_locationLabel}) {
        label->setProperty("hasData", false);
    }

    auto* titleLabel = new QLabel("RFID出入库扫描", this);
    titleLabel->setObjectName("pageTitle");
    auto* subtitleLabel = new QLabel("模拟串口 RFID 读取，并将扫描结果用于入库、出库确认", this);
    subtitleLabel->setObjectName("pageSubtitle");

    auto* titleLayout = new QVBoxLayout;
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->setSpacing(2);
    titleLayout->addWidget(titleLabel);
    titleLayout->addWidget(subtitleLabel);

    auto* statusBanner = new QWidget(this);
    statusBanner->setObjectName("statusBanner");
    auto* statusBannerLayout = new QHBoxLayout(statusBanner);
    statusBannerLayout->setContentsMargins(12, 7, 12, 7);
    statusBannerLayout->setSpacing(10);
    auto* statusName = new QLabel("扫描状态", this);
    statusName->setObjectName("fieldName");
    auto* statusHint = new QLabel("先开始扫描或手动生成标签，再执行入库/出库确认", this);
    statusHint->setObjectName("sectionHint");
    statusHint->setWordWrap(true);
    statusBannerLayout->addWidget(statusName);
    statusBannerLayout->addWidget(m_statusLabel);
    statusBannerLayout->addWidget(statusHint);
    statusBannerLayout->addStretch();

    m_detailCard = new QWidget(this);
    m_detailCard->setObjectName("detailCard");
    auto* detailLayout = new QGridLayout(m_detailCard);
    detailLayout->setContentsMargins(12, 10, 12, 10);
    detailLayout->setHorizontalSpacing(12);
    detailLayout->setVerticalSpacing(8);

    auto* tagName = new QLabel("RFID标签", this);
    auto* productName = new QLabel("对应商品", this);
    auto* locationName = new QLabel("存放库位", this);
    for (QLabel* label : {tagName, productName, locationName}) {
        label->setObjectName("fieldName");
        label->setMinimumWidth(78);
    }
    auto* detailTitle = new QLabel("扫描详情", this);
    detailTitle->setObjectName("sectionTitle");
    detailLayout->addWidget(detailTitle, 0, 0, 1, 4);
    detailLayout->addWidget(tagName, 1, 0);
    detailLayout->addWidget(m_tagLabel, 1, 1);
    detailLayout->addWidget(productName, 1, 2);
    detailLayout->addWidget(m_productLabel, 1, 3);
    detailLayout->addWidget(locationName, 2, 0);
    detailLayout->addWidget(m_locationLabel, 2, 1, 1, 3);
    detailLayout->setColumnStretch(1, 1);
    detailLayout->setColumnStretch(3, 1);

    m_startButton = new QPushButton("开始扫描", this);
    m_stopButton = new QPushButton("停止扫描", this);
    m_manualButton = new QPushButton("手动生成", this);
    m_startButton->setObjectName("primaryButton");
    m_stopButton->setObjectName("dangerButton");
    m_manualButton->setObjectName("secondaryButton");

    m_quantitySpin = new QSpinBox(this);
    m_quantitySpin->setRange(1, 999);
    m_quantitySpin->setValue(1);
    m_quantitySpin->setPrefix("数量：");
    m_quantityHintLabel = new QLabel("单次确认出入库数量，范围 1-999", this);
    m_quantityHintLabel->setObjectName("quantityHint");
    m_quantityHintLabel->setWordWrap(true);

    m_confirmInboundButton = new QPushButton("确认入库", this);
    m_confirmOutboundButton = new QPushButton("确认出库", this);
    m_confirmInboundButton->setObjectName("successButton");
    m_confirmOutboundButton->setObjectName("warningButton");


    auto* operationCard = new QWidget(this);
    operationCard->setObjectName("operationCard");
    auto* operationLayout = new QVBoxLayout(operationCard);
    operationLayout->setContentsMargins(12, 10, 12, 12);
    operationLayout->setSpacing(8);
    auto* operationTitle = new QLabel("操作控制", this);
    operationTitle->setObjectName("sectionTitle");

    auto* controlGroup = new QWidget(this);
    controlGroup->setObjectName("controlGroup");
    auto* controlLayout = new QVBoxLayout(controlGroup);
    controlLayout->setContentsMargins(10, 8, 10, 8);
    controlLayout->setSpacing(8);
    auto* controlTitle = new QLabel("扫描控制", this);
    controlTitle->setObjectName("fieldName");
    auto* controlButtonsLayout = new QHBoxLayout;
    controlButtonsLayout->setContentsMargins(0, 0, 0, 0);
    controlButtonsLayout->setSpacing(8);
    controlButtonsLayout->addWidget(m_startButton);
    controlButtonsLayout->addWidget(m_stopButton);
    controlButtonsLayout->addWidget(m_manualButton);
    controlLayout->addWidget(controlTitle);
    controlLayout->addLayout(controlButtonsLayout);

    auto* quantityGroup = new QWidget(this);
    quantityGroup->setObjectName("quantityGroup");
    auto* quantityLayout = new QVBoxLayout;
    quantityLayout->setContentsMargins(10, 8, 10, 8);
    quantityLayout->setSpacing(5);
    auto* quantityTitle = new QLabel("数量设置", this);
    quantityTitle->setObjectName("fieldName");
    quantityLayout->addWidget(quantityTitle);
    quantityLayout->addWidget(m_quantitySpin);
    quantityLayout->addWidget(m_quantityHintLabel);
    quantityGroup->setLayout(quantityLayout);

    auto* confirmGroup = new QWidget(this);
    confirmGroup->setObjectName("confirmGroup");
    auto* confirmLayout = new QVBoxLayout(confirmGroup);
    confirmLayout->setContentsMargins(10, 8, 10, 8);
    confirmLayout->setSpacing(8);
    auto* confirmTitle = new QLabel("单据确认", this);
    confirmTitle->setObjectName("fieldName");
    auto* confirmButtonsLayout = new QHBoxLayout;
    confirmButtonsLayout->setContentsMargins(0, 0, 0, 0);
    confirmButtonsLayout->setSpacing(8);
    confirmButtonsLayout->addWidget(m_confirmInboundButton);
    confirmButtonsLayout->addWidget(m_confirmOutboundButton);
    confirmLayout->addWidget(confirmTitle);
    confirmLayout->addLayout(confirmButtonsLayout);

    auto* operationBodyLayout = new QGridLayout;
    operationBodyLayout->setContentsMargins(0, 0, 0, 0);
    operationBodyLayout->setHorizontalSpacing(10);
    operationBodyLayout->setVerticalSpacing(8);
    operationBodyLayout->addWidget(controlGroup, 0, 0, 1, 2);
    operationBodyLayout->addWidget(quantityGroup, 1, 0);
    operationBodyLayout->addWidget(confirmGroup, 1, 1);
    operationBodyLayout->setColumnStretch(0, 1);
    operationBodyLayout->setColumnStretch(1, 2);

    operationLayout->addWidget(operationTitle);
    operationLayout->addLayout(operationBodyLayout);

    auto* recordCard = new QWidget(this);
    recordCard->setObjectName("recordCard");
    auto* recordLayout = new QVBoxLayout(recordCard);
    recordLayout->setContentsMargins(12, 10, 12, 12);
    recordLayout->setSpacing(8);

    auto* recordHeaderLayout = new QHBoxLayout;
    recordHeaderLayout->setContentsMargins(0, 0, 0, 0);
    auto* recordTitleLayout = new QVBoxLayout;
    recordTitleLayout->setContentsMargins(0, 0, 0, 0);
    recordTitleLayout->setSpacing(1);
    auto* recordTitle = new QLabel("扫描记录", this);
    recordTitle->setObjectName("sectionTitle");
    auto* recordHint = new QLabel("用于回看本次演示中的标签读取和出入库确认结果", this);
    recordHint->setObjectName("sectionHint");
    recordTitleLayout->addWidget(recordTitle);
    recordTitleLayout->addWidget(recordHint);

    m_clearRecordButton = new QPushButton("清空记录", this);
    m_exportRecordButton = new QPushButton("导出CSV", this);
    m_clearRecordButton->setObjectName("linkButton");
    m_exportRecordButton->setObjectName("linkButton");
    recordHeaderLayout->addLayout(recordTitleLayout);
    recordHeaderLayout->addStretch();
    recordHeaderLayout->addWidget(m_clearRecordButton);
    recordHeaderLayout->addWidget(m_exportRecordButton);

    m_emptyRecordLabel = new QLabel("暂无 RFID 扫描记录\n点击「开始扫描」读取商品标签生成记录", this);
    m_emptyRecordLabel->setObjectName("emptyRecord");
    m_emptyRecordLabel->setAlignment(Qt::AlignCenter);

    m_recordTable = new QTableWidget(this);
    m_recordTable->setObjectName("recordTable");
    m_recordTable->setColumnCount(6);
    m_recordTable->setHorizontalHeaderLabels({"RFID标签", "商品", "库位", "数量", "扫描时间", "操作"});
    m_recordTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recordTable->horizontalHeader()->setHighlightSections(false);
    m_recordTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recordTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recordTable->setAlternatingRowColors(true);
    m_recordTable->setShowGrid(false);
    m_recordTable->verticalHeader()->setVisible(false);
    m_recordTable->verticalHeader()->setDefaultSectionSize(36);
    m_recordTable->setMinimumHeight(180);
    m_recordTable->hide();

    recordLayout->addLayout(recordHeaderLayout);
    recordLayout->addWidget(m_emptyRecordLabel);
    recordLayout->addWidget(m_recordTable);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 12, 16, 14);
    mainLayout->setSpacing(10);
    mainLayout->addLayout(titleLayout);
    mainLayout->addWidget(statusBanner);
    mainLayout->addWidget(m_detailCard);
    mainLayout->addWidget(operationCard);
    mainLayout->addWidget(recordCard, 1);

    setLayout(mainLayout);
    updateScanStatus("未开始扫描", "idle");
    updateActionStates();

    connect(m_startButton, &QPushButton::clicked, this, [this]() {
        if (!m_worker->isRunning()) {
            m_scanning = true;
            updateScanStatus("扫描中", "running");
            updateActionStates();
            m_worker->start();
        }
    });

    connect(m_stopButton, &QPushButton::clicked, this, [this]() {
        if (m_worker->isRunning()) {
            m_worker->stop();
            m_worker->wait();
        }

        m_scanning = false;
        updateScanStatus(m_hasScanResult ? "扫描完成" : "已停止扫描", m_hasScanResult ? "done" : "idle");
        updateActionStates();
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

    connect(m_clearRecordButton, &QPushButton::clicked, this, [this]() {
        clearRecords();
    });

    connect(m_exportRecordButton, &QPushButton::clicked, this, [this]() {
        exportRecords();
    });
}

void RfidSimulatorWidget::generateScan()
{
    int tagIndex = QRandomGenerator::global()->bounded(m_tags.size());
    int productIndex = QRandomGenerator::global()->bounded(m_products.size());
    int locationIndex = QRandomGenerator::global()->bounded(m_locations.size());

    updateScanResult(m_tags.at(tagIndex), m_products.at(productIndex), m_locations.at(locationIndex), "扫描完成");
    appendRecord("手动生成", "已生成");
}

void RfidSimulatorWidget::confirmInbound()
{
    startInventoryTask("入库");
}

void RfidSimulatorWidget::confirmOutbound()
{
    startInventoryTask("出库");
}

void RfidSimulatorWidget::updateScanResult(const QString& tag,
                                           const QString& product,
                                           const QString& location,
                                           const QString& status)
{
    m_tagLabel->setText(tag);
    m_productLabel->setText(product);
    m_locationLabel->setText(location);
    for (QLabel* label : {m_tagLabel, m_productLabel, m_locationLabel}) {
        label->setProperty("hasData", true);
        label->style()->unpolish(label);
        label->style()->polish(label);
    }

    if (m_detailCard) {
        m_detailCard->setStyleSheet("QWidget#detailCard { background: #eff6ff; border: 1px solid #93c5fd; border-radius: 12px; }");
        QTimer::singleShot(260, this, [this]() {
            if (m_detailCard) {
                m_detailCard->setStyleSheet(QString());
            }
        });
    }

    m_hasScanResult = true;
    updateScanStatus(status, status == "扫描中" ? "running" : "done");
    updateActionStates();
}

void RfidSimulatorWidget::updateScanStatus(const QString& status, const QString& style)
{
    m_statusLabel->setText(status);

    if (style == "running") {
        m_statusLabel->setStyleSheet(
            "QLabel#statusBadge { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
            );
    } else if (style == "done") {
        m_statusLabel->setStyleSheet(
            "QLabel#statusBadge { color: #15803d; background: #dcfce7; border: 1px solid #bbf7d0; }"
            );
    } else if (style == "error") {
        m_statusLabel->setStyleSheet(
            "QLabel#statusBadge { color: #b91c1c; background: #fee2e2; border: 1px solid #fecaca; }"
            );
    } else {
        m_statusLabel->setStyleSheet(
            "QLabel#statusBadge { color: #64748b; background: #f1f5f9; border: 1px solid #cbd5e1; }"
            );
    }
}

void RfidSimulatorWidget::updateActionStates()
{
    const bool canStart = m_canOperate && !m_scanning;
    const bool canStop = m_canOperate && m_scanning;
    const bool canConfirm = m_canOperate && m_hasScanResult;

    m_startButton->setEnabled(canStart);
    m_stopButton->setEnabled(canStop);
    m_manualButton->setEnabled(canStart);
    m_quantitySpin->setEnabled(canStart || canConfirm);
    m_confirmInboundButton->setEnabled(canConfirm);
    m_confirmOutboundButton->setEnabled(canConfirm);

    if (m_clearRecordButton && m_exportRecordButton && m_recordTable) {
        const bool hasRecords = m_recordTable->rowCount() > 0;
        m_clearRecordButton->setEnabled(hasRecords);
        m_exportRecordButton->setEnabled(hasRecords);
    }
}

void RfidSimulatorWidget::appendRecord(const QString& action, const QString& result)
{
    if (!m_recordTable) {
        return;
    }

    m_emptyRecordLabel->hide();
    m_recordTable->show();

    const int row = m_recordTable->rowCount();
    m_recordTable->insertRow(row);

    const QStringList values = {
        m_tagLabel->text(),
        m_productLabel->text(),
        m_locationLabel->text(),
        QString::number(m_quantitySpin->value()),
        QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"),
        QString("%1 / %2").arg(action, result)
    };

    for (int column = 0; column < values.size(); ++column) {
        auto* item = new QTableWidgetItem(values.at(column));
        item->setToolTip(values.at(column));
        item->setTextAlignment(column == 3 || column == 5 ? Qt::AlignCenter : Qt::AlignVCenter | Qt::AlignLeft);
        m_recordTable->setItem(row, column, item);
    }

    m_recordTable->scrollToBottom();
    updateActionStates();
}

void RfidSimulatorWidget::clearRecords()
{
    if (!m_recordTable) {
        return;
    }

    m_recordTable->setRowCount(0);
    m_recordTable->hide();
    m_emptyRecordLabel->show();
    updateActionStates();
}

void RfidSimulatorWidget::exportRecords()
{
    if (!m_recordTable || m_recordTable->rowCount() == 0) {
        QMessageBox::information(this, "导出记录", "暂无可导出的 RFID 扫描记录");
        return;
    }

    const QString defaultName = QString("rfid_records_%1.csv")
                                    .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出 RFID 扫描记录",
        defaultName,
        "CSV 文件 (*.csv)"
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法写入目标文件");
        return;
    }

    QTextStream out(&file);
    QStringList headers;
    for (int column = 0; column < m_recordTable->columnCount(); ++column) {
        headers << m_recordTable->horizontalHeaderItem(column)->text();
    }
    out << headers.join(",") << "\n";

    for (int row = 0; row < m_recordTable->rowCount(); ++row) {
        QStringList values;
        for (int column = 0; column < m_recordTable->columnCount(); ++column) {
            const QTableWidgetItem* item = m_recordTable->item(row, column);
            QString value = item ? item->text() : QString();
            value.replace("\"", "\"\"");
            values << QString("\"%1\"").arg(value);
        }
        out << values.join(",") << "\n";
    }

    QMessageBox::information(this, "导出成功", "RFID 扫描记录已导出");
}

void RfidSimulatorWidget::startInventoryTask(const QString& action)
{
    if (m_worker->isRunning()) {
        m_worker->stop();
        m_worker->wait();
    }

    m_scanning = false;
    updateScanStatus(QString("确认%1中").arg(action), "running");
    updateActionStates();

    QString productName = m_productLabel->text();
    QString location = m_locationLabel->text();

    productName = productName.trimmed();
    location = location.trimmed();

    if (!m_hasScanResult || productName == "无" || location == "无") {
        QMessageBox::warning(this, action + "失败", "请先生成一次 RFID 扫描结果");
        updateScanStatus("异常", "error");
        appendRecord(action, "失败：无扫描结果");
        updateActionStates();
        return;
    }

    const int quantity = m_quantitySpin->value();
    auto* worker = new InventoryTaskWorker(action, productName, location, quantity, UserSession::username());

    m_confirmInboundButton->setEnabled(false);
    m_confirmOutboundButton->setEnabled(false);
    m_quantitySpin->setEnabled(false);

    connect(worker, &InventoryTaskWorker::taskFinished,
            this,
            [this](bool success,
                   const QString& action,
                   const QString& product,
                   const QString& taskLocation,
                   int taskQuantity,
                   const QString& message) {
                m_confirmInboundButton->setEnabled(true);
                m_confirmOutboundButton->setEnabled(true);
                m_quantitySpin->setEnabled(true);

                if (!success) {
                    updateScanStatus(action + "失败", "error");
                    appendRecord(action, "失败");
                    updateActionStates();
                    QMessageBox::warning(this, action + "失败", message);
                    return;
                }

                emit inventoryChanged();
                updateScanStatus(action + "完成", "done");
                appendRecord(action, "成功");
                updateActionStates();

                const QString sign = action == "入库" ? "+" : "-";
                QMessageBox::information(
                    this,
                    action + "成功",
                    QString("%1 已在后台线程完成%2，库位：%3，数量 %4%5")
                        .arg(product, action, taskLocation, sign)
                        .arg(taskQuantity)
                    );
            },
            Qt::QueuedConnection);

    QThreadPool::globalInstance()->start(worker);
}
