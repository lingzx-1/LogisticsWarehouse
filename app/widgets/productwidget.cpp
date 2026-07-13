#include "productwidget.h"
#include "uikit.h"
#include "../database/productdao.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QLabel>
#include <QEvent>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QSpinBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QStringConverter>
#include <QColor>
#include <QBrush>
#include <QFont>
#include <QTimer>

namespace {

QTableWidgetItem* createProductItem(const QString& text, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QWidget* createStatusBadge(const QString& status, QWidget* parent)
{
    if (status == "停用") {
        return UiKit::createBadge(status, QColor("#64748b"), QColor("#f1f5f9"), QColor("#cbd5e1"), parent);
    }

    return UiKit::createBadge(status, QColor("#15803d"), QColor("#dcfce7"), QColor("#bbf7d0"), parent);
}

} // namespace

ProductWidget::ProductWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    loadCategories();
    loadProducts();

}

void ProductWidget::setPermissionRole(const QString& role)
{
    const bool admin = role == "管理员";
    const bool operatorUser = role == "仓库操作员";
    const bool canEdit = admin || operatorUser;

    m_addButton->setEnabled(canEdit);
    m_editButton->setEnabled(canEdit);
    m_deleteButton->setEnabled(admin);

    const QString limitedTip = "当前角色只能查询和导出商品资料";
    m_addButton->setToolTip(canEdit ? QString() : limitedTip);
    m_editButton->setToolTip(canEdit ? QString() : limitedTip);
    m_deleteButton->setToolTip(admin ? QString() : "只有管理员可以停用商品");
}

void ProductWidget::setupUi()
{
    setObjectName("productRoot");
    setStyleSheet(
        "QWidget#productRoot { background: #f8fafc; }"
        "QLineEdit, QComboBox {"
        "  min-height: 36px;"
        "  padding: 4px 12px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #1e293b;"
        "}"
        "QLineEdit:hover, QComboBox:hover { border-color: #93c5fd; }"
        "QLineEdit:focus, QComboBox:focus { border-color: #2563eb; }"
        "QPushButton {"
        "  min-height: 36px;"
        "  padding: 5px 16px;"
        "  border-radius: 8px;"
        "  font-weight: 600;"
        "}"
        "QPushButton#primaryButton {"
        "  color: #ffffff;"
        "  background: #2563eb;"
        "  border: 1px solid #2563eb;"
        "}"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton {"
        "  color: #475569;"
        "  background: #ffffff;"
        "  border: 1px solid #cbd5e1;"
        "}"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#secondaryButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QPushButton#warningButton {"
        "  color: #c2410c;"
        "  background: #fff7ed;"
        "  border: 1px solid #fed7aa;"
        "}"
        "QPushButton#warningButton:hover { background: #ffedd5; border-color: #fb923c; }"
        "QPushButton#warningButton:pressed { background: #fed7aa; border-color: #f97316; padding-top: 6px; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; border-color: #e2e8f0; }"
        "QTableWidget#productTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#productTable::item { padding: 11px 12px; border: none; }"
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
    m_searchEdit->setPlaceholderText("搜索商品名称或SKU");
    m_editButton = new QPushButton("编辑商品", this);
    m_deleteButton = new QPushButton("停用商品", this);
    m_refreshButton = new QPushButton("刷新", this);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem("全部分类");
    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItems({"全部状态", "启用", "停用"});

    m_addButton = new QPushButton("新增商品", this);
    m_exportButton = new QPushButton("导出CSV", this);
    m_addButton->setObjectName("primaryButton");
    m_exportButton->setObjectName("secondaryButton");
    m_editButton->setObjectName("secondaryButton");
    m_refreshButton->setObjectName("secondaryButton");
    m_deleteButton->setObjectName("warningButton");

    m_searchEdit->setMinimumWidth(260);
    m_categoryCombo->setMinimumWidth(150);
    m_statusCombo->setMinimumWidth(130);

    auto* filterLayout = new QHBoxLayout;
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(12);
    filterLayout->addWidget(m_searchEdit, 1);
    filterLayout->addWidget(m_categoryCombo);
    filterLayout->addWidget(m_statusCombo);

    auto* actionLayout = new QHBoxLayout;
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(10);
    actionLayout->addStretch();
    actionLayout->addWidget(m_addButton);
    actionLayout->addWidget(m_exportButton);
    actionLayout->addWidget(m_editButton);
    actionLayout->addWidget(m_deleteButton);
    actionLayout->addWidget(m_refreshButton);

    auto* topLayout = new QVBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 4);
    topLayout->setSpacing(10);
    topLayout->addLayout(filterLayout);
    topLayout->addLayout(actionLayout);

    m_table = new QTableWidget(this);
    m_table->setObjectName("productTable");
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品名称", "SKU", "分类", "规格", "单位", "安全库存", "状态"
    });
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setMinimumSectionSize(58);
    m_table->setColumnWidth(0, 64);
    m_table->setColumnWidth(1, 190);
    m_table->setColumnWidth(2, 170);
    m_table->setColumnWidth(3, 140);
    m_table->setColumnWidth(4, 160);
    m_table->setColumnWidth(5, 80);
    m_table->setColumnWidth(6, 120);
    m_table->setColumnWidth(7, 110);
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
    mainLayout->addWidget(UiKit::createPageHeader("商品管理", "维护商品资料、SKU、分类、安全库存和启用状态", this));
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_categoryCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_statusCombo, &QComboBox::currentTextChanged, this, [this]() {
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

    connect(m_addButton, &QPushButton::clicked, this, [this]() {
        showAddDialog();
    });

    connect(m_editButton, &QPushButton::clicked, this, [this]() {
        showEditDialog();
    });

    connect(m_deleteButton, &QPushButton::clicked, this, [this]() {
        deleteSelectedProduct();
    });

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        loadCategories();
        applyFilters();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新");
            m_refreshButton->setEnabled(true);
        });
    });

    connect(m_exportButton, &QPushButton::clicked, this, [this]() {
        exportCsv();
    });
}

void ProductWidget::loadProducts()
{
    ProductDAO dao;
    QString error;
    QList<ProductRecord> products = dao.findAll(&error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "商品加载失败", error);
        return;
    }

    refreshTable(products);
}

void ProductWidget::refreshTable(const QList<ProductRecord>& products)
{
    m_hoveredRow = -1;
    m_table->clearSpans();
    m_table->setRowCount(products.size());

    if (products.isEmpty()) {
        UiKit::showEmptyRow(m_table, "暂无商品数据，或当前筛选条件没有匹配结果");
        return;
    }

    for (int row = 0; row < products.size(); ++row) {
        const ProductRecord& product = products.at(row);

        m_table->setItem(row, 0, createProductItem(QString::number(product.id), Qt::AlignCenter));
        m_table->setItem(row, 1, createProductItem(product.name));
        m_table->setItem(row, 2, createProductItem(product.sku));
        m_table->setItem(row, 3, createProductItem(product.category));
        m_table->setItem(row, 4, createProductItem(product.spec));
        m_table->setItem(row, 5, createProductItem(product.unit, Qt::AlignCenter));

        auto* safetyItem = createProductItem(QString::number(product.safetyStock), Qt::AlignCenter);
        if (product.safetyStock <= 5 && product.status != "停用") {
            QFont warningFont = safetyItem->font();
            warningFont.setBold(true);
            safetyItem->setFont(warningFont);
            safetyItem->setForeground(QBrush(QColor("#ea580c")));
            safetyItem->setBackground(QBrush(QColor("#fff7ed")));
            safetyItem->setToolTip("安全库存偏低，建议补充预警阈值");
        }
        m_table->setItem(row, 6, safetyItem);

        auto* statusItem = UiKit::createHiddenTableItem(product.status);
        m_table->setItem(row, 7, statusItem);
        m_table->setCellWidget(row, 7, createStatusBadge(product.status, m_table));

        refreshRowStyle(row, false);
        m_table->setRowHeight(row, 48);
    }
}

void ProductWidget::refreshRowStyle(int row, bool hovered)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }
    if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return;
    }

    const QString status = UiKit::tableItemValue(m_table->item(row, 7));
    const bool disabled = status == "停用";
    const int safetyStock = m_table->item(row, 6) ? m_table->item(row, 6)->text().toInt() : 0;
    const bool warningStock = safetyStock <= 5 && !disabled;

    for (int col = 0; col < m_table->columnCount(); ++col) {
        QTableWidgetItem* item = m_table->item(row, col);
        if (!item) {
            continue;
        }

        QFont font = item->font();
        font.setBold(col == 6 && warningStock);
        item->setFont(font);

        if (hovered) {
            item->setBackground(QBrush(QColor("#eff6ff")));
            item->setForeground(QBrush(col == 6 && warningStock ? QColor("#ea580c") : QColor("#1e293b")));
            continue;
        }

        if (disabled) {
            item->setBackground(QBrush(QColor("#f1f5f9")));
            item->setForeground(QBrush(QColor("#94a3b8")));
            continue;
        }

        if (col == 6 && warningStock) {
            item->setBackground(QBrush(QColor("#fff7ed")));
            item->setForeground(QBrush(QColor("#ea580c")));
        } else {
            item->setBackground(QBrush());
            item->setForeground(QBrush(QColor("#1e293b")));
        }
    }
}

void ProductWidget::applyFilters()
{
    ProductDAO dao;
    QString error;
    QList<ProductRecord> products;

    QString keyword = m_searchEdit->text().trimmed();
    QString category = m_categoryCombo->currentText();
    QString status = m_statusCombo->currentText();

    if (category == "全部分类") {
        if (keyword.isEmpty()) {
            products = dao.findAll(&error);
        } else {
            products = dao.search(keyword, &error);
        }
    } else {
        products = dao.findByCategory(category, &error);

        if (!keyword.isEmpty()) {
            QList<ProductRecord> filtered;
            for (const ProductRecord& product : products) {
                if (product.name.contains(keyword, Qt::CaseInsensitive) ||
                    product.sku.contains(keyword, Qt::CaseInsensitive)) {
                    filtered.append(product);
                }
            }
            products = filtered;
        }
    }

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "商品筛选失败", error);
        return;
    }

    if (status != "全部状态") {
        QList<ProductRecord> filtered;
        for (const ProductRecord& product : products) {
            if (product.status == status) {
                filtered.append(product);
            }
        }
        products = filtered;
    }

    refreshTable(products);
}

bool ProductWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        refreshRowStyle(previousRow, false);
    }

    return QWidget::eventFilter(watched, event);
}

void ProductWidget::loadCategories()
{
    ProductDAO dao;
    QString error;
    QStringList categories = dao.findCategories(&error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "分类加载失败", error);
        return;
    }

    m_categoryCombo->clear();
    m_categoryCombo->addItem("全部分类");
    m_categoryCombo->addItems(categories);
}

void ProductWidget::showAddDialog()
{
    QDialog dialog(this);
    dialog.setWindowTitle("新增商品");
    UiKit::polishDialog(&dialog);

    auto* nameEdit = new QLineEdit(&dialog);
    auto* skuEdit = new QLineEdit(&dialog);
    auto* categoryEdit = new QLineEdit(&dialog);
    auto* specEdit = new QLineEdit(&dialog);
    auto* unitEdit = new QLineEdit(&dialog);
    auto* safetyStockSpin = new QSpinBox(&dialog);

    unitEdit->setText("件");
    safetyStockSpin->setRange(0, 999999);

    auto* formLayout = new QFormLayout;
    formLayout->addRow("商品名称", nameEdit);
    formLayout->addRow("SKU", skuEdit);
    formLayout->addRow("分类", categoryEdit);
    formLayout->addRow("规格", specEdit);
    formLayout->addRow("单位", unitEdit);
    formLayout->addRow("安全库存", safetyStockSpin);

    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
        &dialog
        );

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    ProductRecord product;
    product.name = nameEdit->text().trimmed();
    product.sku = skuEdit->text().trimmed();
    product.category = categoryEdit->text().trimmed();
    product.spec = specEdit->text().trimmed();
    product.unit = unitEdit->text().trimmed();
    product.safetyStock = safetyStockSpin->value();

    if (product.name.isEmpty() || product.sku.isEmpty()) {
        QMessageBox::warning(this, "新增失败", "商品名称和 SKU 不能为空");
        return;
    }

    ProductDAO dao;
    QString error;
    if (!dao.insert(product, &error)) {
        QMessageBox::warning(this, "新增失败", error);
        return;
    }

    loadCategories();
    applyFilters();
    QMessageBox::information(this, "新增成功", "商品已新增");
}

ProductRecord ProductWidget::selectedProduct() const
{
    ProductRecord product;

    int row = m_table->currentRow();
    if (row < 0 || UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return product;
    }

    product.id = m_table->item(row, 0)->text().toInt();
    product.name = m_table->item(row, 1)->text();
    product.sku = m_table->item(row, 2)->text();
    product.category = m_table->item(row, 3)->text();
    product.spec = m_table->item(row, 4)->text();
    product.unit = m_table->item(row, 5)->text();
    product.safetyStock = m_table->item(row, 6)->text().toInt();
    product.status = UiKit::tableItemValue(m_table->item(row, 7));

    return product;
}

void ProductWidget::showEditDialog()
{
    ProductRecord product = selectedProduct();

    if (product.id <= 0) {
        QMessageBox::warning(this, "编辑失败", "请先选择一条商品记录");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("编辑商品");
    UiKit::polishDialog(&dialog);

    auto* nameEdit = new QLineEdit(product.name, &dialog);
    auto* skuEdit = new QLineEdit(product.sku, &dialog);
    auto* categoryEdit = new QLineEdit(product.category, &dialog);
    auto* specEdit = new QLineEdit(product.spec, &dialog);
    auto* unitEdit = new QLineEdit(product.unit, &dialog);
    auto* safetyStockSpin = new QSpinBox(&dialog);
    auto* statusCombo = new QComboBox(&dialog);
    safetyStockSpin->setRange(0, 999999);
    safetyStockSpin->setValue(product.safetyStock);
    statusCombo->addItems({"启用", "停用"});
    statusCombo->setCurrentText(product.status.isEmpty() ? "启用" : product.status);

    auto* formLayout = new QFormLayout;
    formLayout->addRow("商品名称", nameEdit);
    formLayout->addRow("SKU", skuEdit);
    formLayout->addRow("分类", categoryEdit);
    formLayout->addRow("规格", specEdit);
    formLayout->addRow("单位", unitEdit);
    formLayout->addRow("安全库存", safetyStockSpin);
    formLayout->addRow("状态", statusCombo);

    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
        &dialog
        );

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    product.name = nameEdit->text().trimmed();
    product.sku = skuEdit->text().trimmed();
    product.category = categoryEdit->text().trimmed();
    product.spec = specEdit->text().trimmed();
    product.unit = unitEdit->text().trimmed();
    product.safetyStock = safetyStockSpin->value();
    product.status = statusCombo->currentText();

    if (product.name.isEmpty() || product.sku.isEmpty()) {
        QMessageBox::warning(this, "编辑失败", "商品名称和 SKU 不能为空");
        return;
    }

    ProductDAO dao;
    QString error;

    if (!dao.update(product, &error)) {
        QMessageBox::warning(this, "编辑失败", error);
        return;
    }

    loadCategories();
    applyFilters();
    QMessageBox::information(this, "编辑成功", "商品信息已更新");
}

void ProductWidget::deleteSelectedProduct()
{
    ProductRecord product = selectedProduct();

    if (product.id <= 0) {
        QMessageBox::warning(this, "停用失败", "请先选择一条商品记录");
        return;
    }

    if (product.status == "停用") {
        QMessageBox::information(this, "无需停用", "该商品已经是停用状态");
        return;
    }

    int result = QMessageBox::question(
        this,
        "确认停用",
        QString("确定要停用商品 [%1] 吗？\n停用后不会出现在新订单和出入库操作中，但历史订单、库存和日志仍然保留。").arg(product.name),
        QMessageBox::Yes | QMessageBox::No
        );

    if (result != QMessageBox::Yes) {
        return;
    }

    ProductDAO dao;
    QString error;

    if (!dao.remove(product.id, &error)) {
        QMessageBox::warning(this, "停用失败", error);
        return;
    }

    loadCategories();
    applyFilters();
    QMessageBox::information(this, "停用成功", "商品已停用，历史业务数据已保留");
}

void ProductWidget::exportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出商品",
        "products.csv",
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

    // 写入 UTF-8 BOM，避免 Excel 打开中文乱码
    out << QChar(0xFEFF);

    out << "ID,商品名称,SKU,分类,规格,单位,安全库存,状态\n";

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

    QMessageBox::information(this, "导出成功", "商品数据已导出");
}
