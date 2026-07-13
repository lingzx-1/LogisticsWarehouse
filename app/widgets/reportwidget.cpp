#include "reportwidget.h"
#include "uikit.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QProgressBar>
#include <QStringConverter>
#include <QStringList>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QTableWidgetItem* createReportItem(const QString& text,
                                   Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QGraphicsDropShadowEffect* createSoftShadow(QObject* parent)
{
    auto* shadow = new QGraphicsDropShadowEffect(parent);
    shadow->setBlurRadius(18);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(15, 23, 42, 20));
    return shadow;
}

QProgressBar* createPercentBar(int percent, const QString& color, QWidget* parent)
{
    auto* bar = new QProgressBar(parent);
    bar->setRange(0, 100);
    bar->setValue(qBound(0, percent, 100));
    bar->setTextVisible(true);
    bar->setFormat(QString("%1%").arg(percent));
    bar->setAlignment(Qt::AlignCenter);
    bar->setMinimumHeight(24);
    bar->setStyleSheet(QString(
        "QProgressBar {"
        "  border: 1px solid #dbeafe;"
        "  border-radius: 8px;"
        "  background: #f8fafc;"
        "  color: #1e293b;"
        "  font-weight: 700;"
        "  text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "  border-radius: 7px;"
        "  background: %1;"
        "}"
        ).arg(color));
    return bar;
}

QString chartColorForRow(const QString& name, int row)
{
    if (name.contains("低库存")) {
        return "#f97316";
    }

    if (name.contains("入库")) {
        return "#16a34a";
    }

    if (name.contains("出库")) {
        return "#f97316";
    }

    if (name.contains("异常") || name.contains("未知")) {
        return "#64748b";
    }

    static const QStringList colors = {
        "#2563eb", "#0ea5e9", "#22c55e", "#a855f7", "#14b8a6", "#f59e0b"
    };
    return colors.at(row % colors.size());
}

QString csvValue(QString text)
{
    text.replace("\"", "\"\"");
    return "\"" + text + "\"";
}

void writeRows(QTextStream& out, const QString& title, const QList<ReportRow>& rows)
{
    out << "\n" << csvValue(title) << "\n";
    out << "名称,数量\n";
    for (const ReportRow& row : rows) {
        if (row.name.trimmed().isEmpty() || row.value < 0) {
            continue;
        }
        out << csvValue(row.name) << "," << row.value << "\n";
    }
}

} // namespace

ReportWidget::ReportWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void ReportWidget::setupUi()
{
    setObjectName("reportRoot");
    setStyleSheet(
        "QWidget#reportRoot { background: #f8fafc; }"
        "QLabel#reportTitle { color: #1e293b; font-size: 22px; font-weight: 800; }"
        "QLabel#reportHint { color: #94a3b8; font-size: 13px; }"
        "QComboBox {"
        "  min-height: 36px;"
        "  padding: 4px 12px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #1e293b;"
        "}"
        "QComboBox:hover { border-color: #93c5fd; }"
        "QComboBox:focus { border-color: #2563eb; }"
        "QPushButton { min-height: 36px; padding: 5px 16px; border-radius: 8px; font-weight: 700; }"
        "QPushButton#primaryButton { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton { color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#secondaryButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QFrame#summaryCard { border-radius: 12px; border: 1px solid #e2e8f0; background: #ffffff; }"
        "QFrame#warningSummaryCard { border-radius: 12px; border: 1px solid #fed7aa; background: #fff7ed; }"
        "QLabel#summaryTitle { color: #64748b; font-size: 13px; font-weight: 700; }"
        "QLabel#summaryHint { color: #94a3b8; font-size: 12px; }"
        "QLabel#summaryValue { color: #2563eb; font-size: 28px; font-weight: 900; }"
        "QLabel#warningSummaryValue { color: #ea580c; font-size: 28px; font-weight: 900; }"
        "QLabel#accentLine { border-radius: 3px; }"
        "QGroupBox#reportGroup {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 12px;"
        "  background: #ffffff;"
        "  margin-top: 24px;"
        "  padding: 16px 12px 12px 12px;"
        "  color: #1e293b;"
        "  font-size: 15px;"
        "  font-weight: 800;"
        "}"
        "QGroupBox#reportGroup::title {"
        "  subcontrol-origin: margin;"
        "  subcontrol-position: top left;"
        "  left: 14px;"
        "  padding: 0 6px;"
        "  background: #ffffff;"
        "}"
        "QTableWidget#reportTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#reportTable::item { padding: 10px 12px; border: none; }"
        "QTableWidget#reportTable::item:hover { background: #eff6ff; }"
        "QHeaderView::section {"
        "  padding: 10px;"
        "  border: none;"
        "  border-right: 1px solid #dbeafe;"
        "  background: #eff6ff;"
        "  color: #1e293b;"
        "  font-weight: 800;"
        "}"
        "QScrollBar:vertical { width: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { height: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 28px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
        );

    auto* titleLabel = createTitleLabel("统计报表");
    auto* hintLabel = new QLabel("按周期汇总仓储核心数据，库存风险与业务流转一屏查看", this);
    hintLabel->setObjectName("reportHint");

    auto* titleBlockLayout = new QVBoxLayout;
    titleBlockLayout->setSpacing(4);
    titleBlockLayout->addWidget(titleLabel);
    titleBlockLayout->addWidget(hintLabel);

    m_timeRangeCombo = new QComboBox(this);
    m_timeRangeCombo->addItem("今日");
    m_timeRangeCombo->addItem("本周");
    m_timeRangeCombo->addItem("本月");
    m_timeRangeCombo->addItem("全部");
    m_timeRangeCombo->setMinimumWidth(120);

    m_refreshButton = new QPushButton("刷新统计", this);
    m_exportButton = new QPushButton("导出报表", this);
    m_refreshButton->setObjectName("primaryButton");
    m_exportButton->setObjectName("secondaryButton");

    auto* topLayout = new QHBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);
    topLayout->addLayout(titleBlockLayout);
    topLayout->addStretch();
    topLayout->addWidget(m_timeRangeCombo);
    topLayout->addWidget(m_exportButton);
    topLayout->addWidget(m_refreshButton);

    m_productCountLabel = createValueLabel();
    m_totalInventoryLabel = createValueLabel();
    m_lowStockCountLabel = createValueLabel("warningSummaryValue");
    m_orderCountLabel = createValueLabel();
    m_todayLogCountLabel = createValueLabel();

    auto* summaryLayout = new QGridLayout;
    summaryLayout->setSpacing(14);
    summaryLayout->addWidget(createSummaryCard("商品总数", m_productCountLabel, "当前系统商品档案", "#2563eb"), 0, 0);
    summaryLayout->addWidget(createSummaryCard("库存总数", m_totalInventoryLabel, "实时库存合计", "#0ea5e9"), 0, 1);
    summaryLayout->addWidget(createSummaryCard("低库存记录", m_lowStockCountLabel, "需要优先补货", "#f97316", true), 0, 2);
    summaryLayout->addWidget(createSummaryCard("周期订单", m_orderCountLabel, "按时间筛选统计", "#22c55e"), 0, 3);
    summaryLayout->addWidget(createSummaryCard("周期操作", m_todayLogCountLabel, "按时间筛选统计", "#a855f7"), 0, 4);

    m_categoryTable = createTable("商品分类");
    m_inventoryWarningTable = createTable("库存状态");
    m_orderStatusTable = createTable("订单状态");
    m_logActionTable = createTable("操作类型");

    auto* tableLayout = new QGridLayout;
    tableLayout->setSpacing(14);
    tableLayout->addWidget(createReportGroup("商品分类统计", m_categoryTable), 0, 0);
    tableLayout->addWidget(createReportGroup("库存预警统计", m_inventoryWarningTable), 0, 1);
    tableLayout->addWidget(createReportGroup("订单状态统计", m_orderStatusTable), 1, 0);
    tableLayout->addWidget(createReportGroup("操作日志统计", m_logActionTable), 1, 1);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(summaryLayout);
    mainLayout->addLayout(tableLayout, 1);

    setLayout(mainLayout);

    connect(m_timeRangeCombo, &QComboBox::currentIndexChanged, this, [this]() {
        refreshData();
    });

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        refreshData();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新统计");
            m_refreshButton->setEnabled(true);
        });
    });

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        m_exportButton->setText("导出中...");
        m_exportButton->setEnabled(false);
        exportReportCsv();
        QTimer::singleShot(220, this, [this]() {
            m_exportButton->setText("导出报表");
            m_exportButton->setEnabled(true);
        });
    });
}

QLabel* ReportWidget::createValueLabel(const QString& objectName)
{
    auto* label = new QLabel("0", this);
    label->setObjectName(objectName.isEmpty() ? "summaryValue" : objectName);
    label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return label;
}

QLabel* ReportWidget::createTitleLabel(const QString& text)
{
    auto* label = new QLabel(text, this);
    label->setObjectName("reportTitle");
    return label;
}

QFrame* ReportWidget::createSummaryCard(const QString& title,
                                        QLabel* valueLabel,
                                        const QString& hint,
                                        const QString& accentColor,
                                        bool warning)
{
    auto* card = new QFrame(this);
    card->setObjectName(warning ? "warningSummaryCard" : "summaryCard");
    card->setMinimumHeight(104);
    card->setGraphicsEffect(createSoftShadow(card));

    auto* accentLine = new QLabel(card);
    accentLine->setObjectName("accentLine");
    accentLine->setFixedSize(5, 54);
    accentLine->setStyleSheet(QString("QLabel#accentLine { background: %1; border-radius: 3px; }").arg(accentColor));

    auto* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("summaryTitle");

    auto* hintLabel = new QLabel(hint, card);
    hintLabel->setObjectName("summaryHint");

    auto* textLayout = new QVBoxLayout;
    textLayout->setSpacing(3);
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(valueLabel);
    textLayout->addWidget(hintLabel);

    auto* layout = new QHBoxLayout(card);
    layout->setContentsMargins(16, 13, 16, 13);
    layout->setSpacing(12);
    layout->addWidget(accentLine);
    layout->addLayout(textLayout, 1);

    return card;
}

QGroupBox* ReportWidget::createReportGroup(const QString& title, QTableWidget* table)
{
    auto* group = new QGroupBox(title, this);
    group->setObjectName("reportGroup");
    group->setGraphicsEffect(createSoftShadow(group));

    auto* layout = new QVBoxLayout(group);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(table);
    return group;
}

QTableWidget* ReportWidget::createTable(const QString& firstColumnName)
{
    auto* table = new QTableWidget(this);
    table->setObjectName("reportTable");
    table->setColumnCount(3);
    table->setHorizontalHeaderLabels({firstColumnName, "数量", "占比"});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    table->horizontalHeader()->setHighlightSections(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(44);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setTextElideMode(Qt::ElideRight);
    table->setMinimumHeight(190);
    table->setMouseTracking(true);
    table->viewport()->setMouseTracking(true);
    return table;
}

void ReportWidget::fillTable(QTableWidget* table,
                             const QList<ReportRow>& rows,
                             const QString& warningKeyword)
{
    table->clearSpans();
    QList<ReportRow> validRows;
    int total = 0;
    int maxValue = 0;

    for (const ReportRow& row : rows) {
        const QString name = row.name.trimmed();
        if (name.isEmpty() || row.value < 0) {
            continue;
        }

        validRows.append({name, row.value});
        total += row.value;
        maxValue = qMax(maxValue, row.value);
    }

    if (validRows.isEmpty()) {
        UiKit::showEmptyRow(table, "暂无统计数据");
        return;
    }

    table->setRowCount(validRows.size());

    for (int row = 0; row < validRows.size(); ++row) {
        const ReportRow& item = validRows.at(row);
        const int percent = total > 0 ? qRound(item.value * 100.0 / total) : 0;
        const bool warningRow = !warningKeyword.isEmpty() && item.name.contains(warningKeyword);
        const QString chartColor = chartColorForRow(item.name, row);

        auto* nameItem = createReportItem(item.name);
        auto* valueItem = createReportItem(QString::number(item.value), Qt::AlignCenter);

        if (warningRow) {
            nameItem->setForeground(QColor("#c2410c"));
            valueItem->setForeground(QColor("#c2410c"));
            QFont font = nameItem->font();
            font.setBold(true);
            nameItem->setFont(font);
            valueItem->setFont(font);
        }

        table->setItem(row, 0, nameItem);
        table->setItem(row, 1, valueItem);
        table->setCellWidget(row, 2, createPercentBar(maxValue > 0 ? percent : 0, chartColor, table));
    }
}

ReportDAO::DateRange ReportWidget::currentDateRange() const
{
    switch (m_timeRangeCombo ? m_timeRangeCombo->currentIndex() : 0) {
    case 0:
        return ReportDAO::DateRange::Today;
    case 1:
        return ReportDAO::DateRange::ThisWeek;
    case 2:
        return ReportDAO::DateRange::ThisMonth;
    case 3:
    default:
        return ReportDAO::DateRange::All;
    }
}

QString ReportWidget::currentRangeText() const
{
    return m_timeRangeCombo ? m_timeRangeCombo->currentText() : "今日";
}

void ReportWidget::refreshData()
{
    ReportDAO dao;
    const ReportDAO::DateRange range = currentDateRange();
    const ReportSummary summary = dao.summary(range);

    m_productCountLabel->setText(QString::number(summary.productCount));
    m_totalInventoryLabel->setText(QString::number(summary.totalInventory));
    m_lowStockCountLabel->setText(QString::number(summary.lowStockCount));
    m_orderCountLabel->setText(QString::number(summary.orderCount));
    m_todayLogCountLabel->setText(QString::number(summary.todayLogCount));

    fillTable(m_categoryTable, dao.productCategoryStats());
    fillTable(m_inventoryWarningTable, dao.inventoryWarningStats(), "低库存");
    fillTable(m_orderStatusTable, dao.orderStatusStats(range));
    fillTable(m_logActionTable, dao.logActionStats(range));
}

void ReportWidget::exportReportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出报表",
        "warehouse_report.csv",
        "CSV Files (*.csv)"
        );

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "导出失败", "无法创建文件");
        return;
    }

    ReportDAO dao;
    const ReportDAO::DateRange range = currentDateRange();
    const ReportSummary summary = dao.summary(range);

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QChar(0xFEFF);
    out << "仓储统计报表\n";
    out << "统计周期," << csvValue(currentRangeText()) << "\n";
    out << "\n核心指标\n";
    out << "商品总数,库存总数,低库存记录,周期订单,周期操作\n";
    out << summary.productCount << ","
        << summary.totalInventory << ","
        << summary.lowStockCount << ","
        << summary.orderCount << ","
        << summary.todayLogCount << "\n";

    writeRows(out, "商品分类统计", dao.productCategoryStats());
    writeRows(out, "库存预警统计", dao.inventoryWarningStats());
    writeRows(out, "订单状态统计", dao.orderStatusStats(range));
    writeRows(out, "操作日志统计", dao.logActionStats(range));

    file.close();
    QMessageBox::information(this, "导出成功", "统计报表已导出为 CSV，可直接用 Excel 打开");
}
