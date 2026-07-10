#include "inventorywidget.h"
#include "qsqlerror.h"
#include "qsqlquery.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QLineEdit>
#include <QColor>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QStringList>

InventoryWidget::InventoryWidget(QWidget *parent)
    : QWidget(parent)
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
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索商品名称、SKU或库位");

    m_refreshButton = new QPushButton("刷新库存", this);
    m_exportButton = new QPushButton("导出CSV", this);

    auto* topLayout = new QHBoxLayout;
    topLayout->addWidget(m_searchEdit);
    topLayout->addWidget(m_refreshButton);
    topLayout->addWidget(m_exportButton);
    topLayout->addStretch();

    m_table = new QTableWidget(this);
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品ID", "商品名称", "SKU", "分类", "库位", "数量", "安全库存"
    });

    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        applyFilters();
    });

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        exportCsv();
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
    m_table->setRowCount(records.size());

    for (int row = 0; row < records.size(); ++row) {
        const InventoryItem& record = records.at(row);

        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(record.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(QString::number(record.productId)));
        m_table->setItem(row, 2, new QTableWidgetItem(record.productName));
        m_table->setItem(row, 3, new QTableWidgetItem(record.sku));
        m_table->setItem(row, 4, new QTableWidgetItem(record.category));
        m_table->setItem(row, 5, new QTableWidgetItem(record.location));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(record.quantity)));
        m_table->setItem(row, 7, new QTableWidgetItem(QString::number(record.safetyStock)));

        if (record.quantity <= record.safetyStock) {
            for (int col = 0; col < m_table->columnCount(); ++col) {
                m_table->item(row, col)->setBackground(QColor(255, 220, 220));
            }
        }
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

    m_table->setRowCount(items.size());

    for (int row = 0; row < items.size(); ++row) {
        const InventoryItem& item = items[row];

        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(item.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(QString::number(item.productId)));
        m_table->setItem(row, 2, new QTableWidgetItem(item.productName));
        m_table->setItem(row, 3, new QTableWidgetItem(item.sku));
        m_table->setItem(row, 4, new QTableWidgetItem(item.category));
        m_table->setItem(row, 5, new QTableWidgetItem(item.location));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(item.quantity)));
        m_table->setItem(row, 7, new QTableWidgetItem(QString::number(item.safetyStock)));

        if (item.quantity <= item.safetyStock) {
            for (int col = 0; col < m_table->columnCount(); ++col) {
                m_table->item(row, col)->setBackground(QColor(255, 220, 220));
            }
        }
    }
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

    out << "库存ID,商品ID,商品名称,SKU,分类,库位,库存数量,安全库存\n";

    for (int row = 0; row < m_table->rowCount(); ++row) {
        QStringList values;

        for (int col = 0; col < m_table->columnCount(); ++col) {
            QTableWidgetItem* item = m_table->item(row, col);
            QString text = item ? item->text() : "";
            text.replace("\"", "\"\"");
            values << "\"" + text + "\"";
        }

        out << values.join(",") << "\n";
    }

    file.close();

    QMessageBox::information(this, "导出成功", "库存数据已导出");
}
