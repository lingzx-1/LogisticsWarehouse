#include "inventorywidget.h"
#include "uikit.h"
#include "qsqlerror.h"
#include "qsqlquery.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QColor>
#include <QBrush>
#include <QEvent>
#include <QFileDialog>
#include <QFile>
#include <QFont>
#include <QProgressBar>
#include <QTextStream>
#include <QStringList>
#include <QTimer>

namespace {

QTableWidgetItem* createInventoryItem(const QString& text, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QProgressBar* createUtilizationBar(int percent, QWidget* parent)
{
    auto* bar = new QProgressBar(parent);
    bar->setRange(0, 100);
    bar->setValue(qBound(0, percent, 100));
    bar->setTextVisible(true);
    bar->setFormat(QString("%1%").arg(percent));
    bar->setAlignment(Qt::AlignCenter);
    bar->setMinimumHeight(24);

    const bool overloaded = percent > 100;
    const bool high = percent >= 80 && percent <= 100;
    const QString chunkColor = overloaded ? "#ef4444" : (high ? "#f97316" : "#2563eb");
    const QString backgroundColor = overloaded ? "#fee2e2" : (high ? "#ffedd5" : "#dbeafe");
    const QString borderColor = overloaded ? "#fecaca" : (high ? "#fed7aa" : "#bfdbfe");

    bar->setStyleSheet(QString(
        "QProgressBar {"
        "  border: 1px solid %1;"
        "  border-radius: 8px;"
        "  background: %2;"
        "  color: #1e293b;"
        "  font-weight: 700;"
        "  text-align: center;"
        "}"
        "QProgressBar::chunk {"
        "  border-radius: 7px;"
        "  background: %3;"
        "}"
        ).arg(borderColor, backgroundColor, chunkColor));

    return bar;
}

} // namespace

InventoryWidget::InventoryWidget(QWidget *parent)
    : QWidget(parent),
    m_lowStockOnly(false)
{
    setupUi();
    applyFilters();
}

void InventoryWidget::refreshData()
{
    applyFilters();
}

void InventoryWidget::setupUi()
{
    setObjectName("inventoryRoot");
    setStyleSheet(
        "QWidget#inventoryRoot { background: #f8fafc; }"
        "QLineEdit {"
        "  min-height: 36px;"
        "  padding: 4px 12px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #1e293b;"
        "}"
        "QLineEdit:hover { border-color: #93c5fd; }"
        "QLineEdit:focus { border-color: #2563eb; }"
        "QPushButton {"
        "  min-height: 36px;"
        "  padding: 5px 16px;"
        "  border-radius: 8px;"
        "  font-weight: 600;"
        "}"
        "QPushButton#primaryButton { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton { color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#secondaryButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QPushButton#warningButton { color: #c2410c; background: #fff7ed; border: 1px solid #fed7aa; }"
        "QPushButton#warningButton:hover { background: #ffedd5; border-color: #fb923c; }"
        "QPushButton#warningButton:pressed { background: #fed7aa; border-color: #f97316; padding-top: 6px; }"
        "QTableWidget#inventoryTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#inventoryTable::item { padding: 11px 12px; border: none; }"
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

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索商品名称、SKU或库位");

    m_refreshButton = new QPushButton("刷新库存", this);
    m_lowStockButton = new QPushButton("低库存", this);
    m_exportButton = new QPushButton("导出CSV", this);
    m_refreshButton->setObjectName("primaryButton");
    m_lowStockButton->setObjectName("warningButton");
    m_exportButton->setObjectName("secondaryButton");
    m_searchEdit->setMinimumWidth(320);

    auto* topLayout = new QHBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 4);
    topLayout->setSpacing(12);
    topLayout->addWidget(m_searchEdit, 1);
    topLayout->addSpacing(8);
    topLayout->addWidget(m_refreshButton);
    topLayout->addWidget(m_lowStockButton);
    topLayout->addWidget(m_exportButton);
    topLayout->addStretch();

    m_table = new QTableWidget(this);
    m_table->setObjectName("inventoryTable");
    m_table->setColumnCount(10);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品ID", "商品名称", "SKU", "分类", "库位", "数量", "容量", "利用率", "安全库存"
    });

    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setMinimumSectionSize(58);
    m_table->setColumnWidth(0, 64);
    m_table->setColumnWidth(1, 84);
    m_table->setColumnWidth(2, 190);
    m_table->setColumnWidth(3, 170);
    m_table->setColumnWidth(4, 130);
    m_table->setColumnWidth(5, 120);
    m_table->setColumnWidth(6, 90);
    m_table->setColumnWidth(7, 90);
    m_table->setColumnWidth(8, 150);
    m_table->setColumnWidth(9, 120);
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
    mainLayout->addWidget(UiKit::createPageHeader("库存管理", "查看库存数量、库位容量、利用率和安全库存预警", this));
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        applyFilters();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新库存");
            m_refreshButton->setEnabled(true);
        });
    });

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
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

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        exportCsv();
    });

    connect(m_lowStockButton, &QPushButton::clicked, this, [this]() {
        m_lowStockOnly = !m_lowStockOnly;

        if (m_lowStockOnly) {
            m_lowStockButton->setText("显示全部库存");
            m_searchEdit->clear();
        } else {
            m_lowStockButton->setText("低库存");
        }

        applyFilters();
    });
}

void InventoryWidget::loadInventory()
{
    InventoryDAO dao;
    QString error;
    QVector<InventoryItem> records = dao.findAll();

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "库存加载失败", error);
        return;
    }

    refreshTable(records);
}

void InventoryWidget::refreshTable(const QList<InventoryItem>& records)
{
    m_hoveredRow = -1;
    m_table->clearSpans();
    m_table->setRowCount(records.size());

    if (records.isEmpty()) {
        UiKit::showEmptyRow(m_table, m_lowStockOnly ? "当前没有低库存记录" : "暂无库存数据，或当前搜索没有匹配结果");
        return;
    }

    for (int row = 0; row < records.size(); ++row) {
        const InventoryItem& record = records.at(row);

        m_table->setItem(row, 0, createInventoryItem(QString::number(record.id), Qt::AlignCenter));
        m_table->setItem(row, 1, createInventoryItem(QString::number(record.productId), Qt::AlignCenter));
        m_table->setItem(row, 2, createInventoryItem(record.productName));
        m_table->setItem(row, 3, createInventoryItem(record.sku));
        m_table->setItem(row, 4, createInventoryItem(record.category));
        m_table->setItem(row, 5, createInventoryItem(record.location, Qt::AlignCenter));
        m_table->setItem(row, 6, createInventoryItem(QString::number(record.quantity), Qt::AlignCenter));
        m_table->setItem(row, 7, createInventoryItem(QString::number(record.capacity), Qt::AlignCenter));
        m_table->setItem(row, 8, UiKit::createHiddenTableItem(QString("%1%").arg(record.utilizationPercent())));
        m_table->setCellWidget(row, 8, createUtilizationBar(record.utilizationPercent(), m_table));
        m_table->setItem(row, 9, createInventoryItem(QString::number(record.safetyStock), Qt::AlignCenter));

        refreshRowStyle(row, false);
        m_table->setRowHeight(row, 48);
    }
}

void InventoryWidget::refreshRowStyle(int row, bool hovered)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }
    if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return;
    }

    const int quantity = m_table->item(row, 6) ? m_table->item(row, 6)->text().toInt() : 0;
    const int capacity = m_table->item(row, 7) ? m_table->item(row, 7)->text().toInt() : 0;
    const int safetyStock = m_table->item(row, 9) ? m_table->item(row, 9)->text().toInt() : 0;
    const bool lowStock = quantity <= safetyStock;
    const bool overloaded = capacity > 0 && quantity > capacity;

    QColor foreground("#1e293b");
    QColor background;
    if (hovered) {
        background = QColor("#eff6ff");
    } else if (overloaded) {
        background = QColor("#fee2e2");
        foreground = QColor("#b91c1c");
    } else if (lowStock) {
        background = QColor("#fff7ed");
        foreground = QColor("#c2410c");
    }

    for (int col = 0; col < m_table->columnCount(); ++col) {
        QTableWidgetItem* item = m_table->item(row, col);
        if (!item) {
            continue;
        }

        QFont font = item->font();
        font.setBold((lowStock || overloaded) && (col == 6 || col == 8 || col == 9));
        item->setFont(font);
        item->setBackground(background.isValid() ? QBrush(background) : QBrush());
        item->setForeground(QBrush((lowStock || overloaded) && (col == 6 || col == 8 || col == 9)
                                       ? foreground
                                       : QColor("#1e293b")));
    }
}

void InventoryWidget::applyFilters()
{
    QString keyword = m_searchEdit->text().trimmed();

    InventoryDAO dao;
    QVector<InventoryItem> items;
    if (keyword.isEmpty()) {
        items = dao.findAll();
    } else {
        items = dao.search(keyword);
    }

    QVector<InventoryItem> filteredItems;

    for (const InventoryItem& item : items) {
        if (m_lowStockOnly && item.quantity > item.safetyStock) {
            continue;
        }

        filteredItems.append(item);
    }

    refreshTable(filteredItems);
}

bool InventoryWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        refreshRowStyle(previousRow, false);
    }

    return QWidget::eventFilter(watched, event);
}

void InventoryWidget::exportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出库存",
        "inventory.csv",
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
    out << "库存ID,商品ID,商品名称,SKU,分类,库位,库存数量,容量,利用率,安全库存\n";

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

    QMessageBox::information(this, "导出成功", "库存数据已导出");
}

void InventoryWidget::showLowStockOnly()
{
    m_lowStockOnly = true;
    m_lowStockButton->setText("显示全部库存");

    if (m_searchEdit) {
        m_searchEdit->clear();
    }

    applyFilters();
}

void InventoryWidget::showLocation(const QString& location)
{
    m_lowStockOnly = false;
    m_lowStockButton->setText("低库存");

    if (m_searchEdit) {
        m_searchEdit->setText(location);
    }

    applyFilters();
}
