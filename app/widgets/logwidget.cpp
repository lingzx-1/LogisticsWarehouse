#include "logwidget.h"
#include "uikit.h"
#include "../database/logdao.h"

#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QComboBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QBrush>
#include <QColor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFont>
#include <QFormLayout>
#include <QLabel>
#include <QSet>
#include <QStringConverter>
#include <QTimer>

namespace {

QTableWidgetItem* createLogItem(const QString& text, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QWidget* createLogBadge(const QString& text,
                        const QColor& textColor,
                        const QColor& backgroundColor,
                        const QColor& borderColor,
                        QWidget* parent)
{
    auto* wrapper = new QWidget(parent);
    wrapper->setStyleSheet("background: transparent;");

    auto* badge = new QLabel(text, wrapper);
    badge->setAlignment(Qt::AlignCenter);
    badge->setMinimumWidth(qMax(86, text.size() * 16 + 28));
    badge->setFixedHeight(24);
    badge->setToolTip(text);
    badge->setStyleSheet(QString(
        "QLabel {"
        "  color: %1;"
        "  background: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 12px;"
        "  font-weight: 800;"
        "  padding: 0 10px;"
        "}"
        ).arg(textColor.name(), backgroundColor.name(), borderColor.name()));

    auto* layout = new QHBoxLayout(wrapper);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->addWidget(badge, 0, Qt::AlignCenter);
    return wrapper;
}

QWidget* createActionBadge(const QString& action, QWidget* parent)
{
    if (action.contains("入库")) {
        return createLogBadge(action, QColor("#15803d"), QColor("#dcfce7"), QColor("#bbf7d0"), parent);
    }

    if (action.contains("出库")) {
        return createLogBadge(action, QColor("#c2410c"), QColor("#ffedd5"), QColor("#fed7aa"), parent);
    }

    if (action.contains("订单")) {
        return createLogBadge(action, QColor("#1d4ed8"), QColor("#dbeafe"), QColor("#bfdbfe"), parent);
    }

    if (action.contains("库位")) {
        return createLogBadge(action, QColor("#475569"), QColor("#f1f5f9"), QColor("#cbd5e1"), parent);
    }

    return createLogBadge(action, QColor("#475569"), QColor("#f1f5f9"), QColor("#cbd5e1"), parent);
}

} // namespace

LogWidget::LogWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    applyFilters();
}

void LogWidget::refreshData()
{
    applyFilters();
}

void LogWidget::setupUi()
{
    setObjectName("logRoot");
    setStyleSheet(
        "QWidget#logRoot { background: #f8fafc; }"
        "QLineEdit, QComboBox { min-height: 36px; padding: 4px 12px; border: 1px solid #cbd5e1; border-radius: 8px; background: #ffffff; color: #1e293b; }"
        "QLineEdit:hover, QComboBox:hover { border-color: #93c5fd; }"
        "QLineEdit:focus, QComboBox:focus { border-color: #2563eb; }"
        "QPushButton { min-height: 36px; padding: 5px 16px; border-radius: 8px; font-weight: 700; }"
        "QPushButton#primaryButton { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton { color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#secondaryButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QTableWidget#logTable { border: 1px solid #e2e8f0; border-radius: 10px; background: #ffffff; alternate-background-color: #f8fafc; gridline-color: #eef2f7; selection-background-color: #dbeafe; selection-color: #1e293b; }"
        "QTableWidget#logTable::item { padding: 11px 12px; border: none; }"
        "QHeaderView::section { padding: 10px; border: none; border-right: 1px solid #dbeafe; background: #eff6ff; color: #1e293b; font-weight: 800; }"
        "QScrollBar:vertical { width: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { height: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 28px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
        );

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索商品名称、库位、操作类型或操作人");

    m_actionCombo = new QComboBox(this);
    m_actionCombo->addItem("全部操作");
    m_actionCombo->addItem("RFID入库");
    m_actionCombo->addItem("RFID出库");
    m_actionCombo->addItem("订单入库");
    m_actionCombo->addItem("订单出库");

    m_dateCombo = new QComboBox(this);
    m_dateCombo->addItem("全部日期");
    m_dateCombo->addItem("今天");
    m_dateCombo->addItem("最近7天");
    m_dateCombo->addItem("最近30天");

    m_operatorCombo = new QComboBox(this);
    m_operatorCombo->addItem("全部人员");

    m_refreshButton = new QPushButton("刷新日志", this);
    m_exportButton = new QPushButton("导出CSV", this);
    m_resetButton = new QPushButton("重置", this);
    m_exportButton->setObjectName("primaryButton");
    m_refreshButton->setObjectName("secondaryButton");
    m_resetButton->setObjectName("secondaryButton");

    m_searchEdit->setMinimumWidth(280);
    m_actionCombo->setMinimumWidth(140);
    m_dateCombo->setMinimumWidth(120);
    m_operatorCombo->setMinimumWidth(130);

    auto* topLayout = new QHBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);
    topLayout->addWidget(m_searchEdit, 1);
    topLayout->addWidget(m_actionCombo);
    topLayout->addWidget(m_dateCombo);
    topLayout->addWidget(m_operatorCombo);
    topLayout->addWidget(m_resetButton);
    topLayout->addWidget(m_refreshButton);
    topLayout->addWidget(m_exportButton);

    m_table = new QTableWidget(this);
    m_table->setObjectName("logTable");
    m_table->setColumnCount(9);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品名称", "操作类型", "数量", "库位", "操作前", "操作后", "操作人", "操作时间"
    });
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setMinimumSectionSize(56);
    m_table->setColumnWidth(0, 70);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 150);
    m_table->setColumnWidth(3, 90);
    m_table->setColumnWidth(4, 140);
    m_table->setColumnWidth(5, 110);
    m_table->setColumnWidth(6, 110);
    m_table->setColumnWidth(7, 120);
    m_table->setColumnWidth(8, 190);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setTextElideMode(Qt::ElideNone);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->viewport()->installEventFilter(this);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(48);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);
    mainLayout->addWidget(UiKit::createPageHeader("操作日志", "追踪库存变更、操作类型、操作人员和时间记录", this));
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);


    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        applyFilters();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新日志");
            m_refreshButton->setEnabled(true);
        });
    });

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        applyFilters();
    });

    connect(m_actionCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_dateCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_operatorCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_resetButton, &QPushButton::clicked, this, [this]() {
        resetFilters();
    });

    connect(m_table, &QTableWidget::cellEntered, this, [this](int row, int) {
        if (row == m_hoveredRow) {
            return;
        }

        const int previousRow = m_hoveredRow;
        m_hoveredRow = row;
        refreshRowStyle(previousRow, false);
        refreshRowStyle(m_hoveredRow, true);
    });

    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) {
        showLogDetail(row);
    });

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        m_exportButton->setText("导出中...");
        m_exportButton->setEnabled(false);
        exportCsv();
        m_exportButton->setText("导出CSV");
        m_exportButton->setEnabled(true);
    });

}

void LogWidget::loadLogs()
{
    LogDAO dao;
    QVector<LogItem> logs = dao.findAll();

    refreshOperators(logs);
    refreshTable(logs);
}

void LogWidget::refreshTable(const QVector<LogItem>& logs)
{
    m_hoveredRow = -1;
    m_table->clearSpans();
    m_table->setRowCount(logs.size());

    if (logs.isEmpty()) {
        UiKit::showEmptyRow(m_table, "暂无操作日志，或当前筛选条件没有匹配结果");
        return;
    }

    for (int row = 0; row < logs.size(); ++row) {
        const LogItem& item = logs[row];
        const bool increased = item.afterQuantity > item.beforeQuantity;
        const bool decreased = item.afterQuantity < item.beforeQuantity;

        m_table->setItem(row, 0, createLogItem(QString::number(item.id), Qt::AlignCenter));
        m_table->setItem(row, 1, createLogItem(item.productName));
        m_table->setItem(row, 2, UiKit::createHiddenTableItem(item.action));
        m_table->setItem(row, 3, createLogItem(QString::number(item.quantity), Qt::AlignCenter));
        m_table->setItem(row, 4, createLogItem(item.location, Qt::AlignCenter));
        m_table->setItem(row, 5, createLogItem(QString::number(item.beforeQuantity), Qt::AlignCenter));
        m_table->setItem(row, 6, createLogItem(QString::number(item.afterQuantity), Qt::AlignCenter));
        m_table->setItem(row, 7, createLogItem(item.operatorName, Qt::AlignCenter));
        m_table->setItem(row, 8, createLogItem(item.createdAt, Qt::AlignCenter));
        m_table->setCellWidget(row, 2, createActionBadge(item.action, m_table));

        QFont quantityFont = m_table->item(row, 6)->font();
        quantityFont.setBold(true);
        m_table->item(row, 6)->setFont(quantityFont);
        if (increased) {
            m_table->item(row, 6)->setForeground(QBrush(QColor("#15803d")));
            m_table->item(row, 6)->setToolTip(QString("库存增加：%1 -> %2").arg(item.beforeQuantity).arg(item.afterQuantity));
        } else if (decreased) {
            m_table->item(row, 6)->setForeground(QBrush(QColor("#dc2626")));
            m_table->item(row, 6)->setToolTip(QString("库存减少：%1 -> %2").arg(item.beforeQuantity).arg(item.afterQuantity));
        }

        refreshRowStyle(row, false);
        m_table->setRowHeight(row, 48);
    }

    m_table->resizeColumnToContents(2);
    m_table->setColumnWidth(2, qMax(m_table->columnWidth(2), 150));
}

void LogWidget::refreshOperators(const QVector<LogItem>& logs)
{
    if (!m_operatorCombo) {
        return;
    }

    const QString current = m_operatorCombo->currentText();
    QSet<QString> seen;
    QStringList operators;
    for (const LogItem& item : logs) {
        if (item.operatorName.isEmpty() || seen.contains(item.operatorName)) {
            continue;
        }
        seen.insert(item.operatorName);
        operators << item.operatorName;
    }
    operators.sort();

    m_operatorCombo->blockSignals(true);
    m_operatorCombo->clear();
    m_operatorCombo->addItem("全部人员");
    m_operatorCombo->addItems(operators);
    const int index = m_operatorCombo->findText(current);
    m_operatorCombo->setCurrentIndex(index >= 0 ? index : 0);
    m_operatorCombo->blockSignals(false);
}

void LogWidget::refreshRowStyle(int row, bool hovered)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }
    if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return;
    }

    const int beforeQuantity = m_table->item(row, 5) ? m_table->item(row, 5)->text().toInt() : 0;
    const int afterQuantity = m_table->item(row, 6) ? m_table->item(row, 6)->text().toInt() : 0;

    for (int col = 0; col < m_table->columnCount(); ++col) {
        QTableWidgetItem* item = m_table->item(row, col);
        if (!item) {
            continue;
        }

        if (hovered) {
            item->setBackground(QBrush(QColor("#eff6ff")));
        } else {
            item->setBackground(QBrush());
        }

        if (col == 6 && afterQuantity > beforeQuantity) {
            item->setForeground(QBrush(QColor("#15803d")));
        } else if (col == 6 && afterQuantity < beforeQuantity) {
            item->setForeground(QBrush(QColor("#dc2626")));
        } else {
            item->setForeground(QBrush(QColor("#1e293b")));
        }
    }
}

void LogWidget::applyFilters()
{
    QString keyword = m_searchEdit->text().trimmed();
    QString action = m_actionCombo->currentText().trimmed();
    QString dateRange = m_dateCombo->currentText().trimmed();
    QString operatorName = m_operatorCombo ? m_operatorCombo->currentText().trimmed() : QString();

    if (action == "全部操作") {
        action.clear();
    }

    if (dateRange == "全部日期") {
        dateRange.clear();
    }

    if (operatorName == "全部人员") {
        operatorName.clear();
    }

    LogDAO dao;
    refreshOperators(dao.findAll());
    QVector<LogItem> logs = dao.search(keyword, action, dateRange);

    if (!operatorName.isEmpty()) {
        QVector<LogItem> filtered;
        for (const LogItem& item : logs) {
            if (item.operatorName == operatorName) {
                filtered.append(item);
            }
        }
        logs = filtered;
    }

    refreshTable(logs);
}

void LogWidget::resetFilters()
{
    m_searchEdit->clear();
    m_actionCombo->setCurrentIndex(0);
    m_dateCombo->setCurrentIndex(0);
    if (m_operatorCombo) {
        m_operatorCombo->setCurrentIndex(0);
    }
    applyFilters();
}

void LogWidget::showLogDetail(int row)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }
    if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("日志详情");
    dialog.resize(520, 420);

    auto* formLayout = new QFormLayout;
    for (int col = 0; col < m_table->columnCount(); ++col) {
        const QString title = m_table->horizontalHeaderItem(col) ? m_table->horizontalHeaderItem(col)->text() : QString();
        const QString value = UiKit::tableItemValue(m_table->item(row, col));
        auto* valueLabel = new QLabel(value, &dialog);
        valueLabel->setWordWrap(true);
        valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        formLayout->addRow(title + "：", valueLabel);
    }

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.exec();
}

bool LogWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        refreshRowStyle(previousRow, false);
    }

    return QWidget::eventFilter(watched, event);
}


void LogWidget::exportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出日志",
        "operation_logs.csv",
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

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << QChar(0xFEFF);
    out << "ID,商品名称,操作类型,数量,库位,操作前,操作后,操作人,操作时间\n";

    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
            continue;
        }
        QStringList values;

        for (int col = 0; col < m_table->columnCount(); ++col) {
            QTableWidgetItem* item = m_table->item(row, col);
            QString text = UiKit::tableItemValue(item);
            text.replace("\"", "\"\"");
            values << "\"" + text + "\"";
        }

        out << values.join(",") << "\n";
    }

    file.close();

    QMessageBox::information(this, "导出成功", "操作日志已导出");
}
