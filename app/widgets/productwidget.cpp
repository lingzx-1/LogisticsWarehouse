#include "productwidget.h"
#include "../database/productdao.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidgetItem>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QSpinBox>

ProductWidget::ProductWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    loadCategories();
    loadProducts();

}

void ProductWidget::setupUi()
{
    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索商品名称或SKU");
    m_editButton = new QPushButton("编辑商品", this);
    m_deleteButton = new QPushButton("删除商品", this);
    m_refreshButton = new QPushButton("刷新", this);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem("全部分类");

    m_addButton = new QPushButton("新增商品", this);

    auto* topLayout = new QHBoxLayout;
    topLayout->addWidget(m_searchEdit);
    topLayout->addWidget(m_categoryCombo);
    topLayout->addWidget(m_addButton);
    topLayout->addWidget(m_editButton);
    topLayout->addWidget(m_deleteButton);
    topLayout->addWidget(m_refreshButton);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({
        "ID", "商品名称", "SKU", "分类", "规格", "单位", "安全库存"
    });
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_categoryCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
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
        loadCategories();
        applyFilters();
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
    m_table->setRowCount(products.size());

    for (int row = 0; row < products.size(); ++row) {
        const ProductRecord& product = products.at(row);

        m_table->setItem(row, 0, new QTableWidgetItem(QString::number(product.id)));
        m_table->setItem(row, 1, new QTableWidgetItem(product.name));
        m_table->setItem(row, 2, new QTableWidgetItem(product.sku));
        m_table->setItem(row, 3, new QTableWidgetItem(product.category));
        m_table->setItem(row, 4, new QTableWidgetItem(product.spec));
        m_table->setItem(row, 5, new QTableWidgetItem(product.unit));
        m_table->setItem(row, 6, new QTableWidgetItem(QString::number(product.safetyStock)));
    }
}

void ProductWidget::applyFilters()
{
    ProductDAO dao;
    QString error;
    QList<ProductRecord> products;

    QString keyword = m_searchEdit->text().trimmed();
    QString category = m_categoryCombo->currentText();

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

    refreshTable(products);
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
    if (row < 0) {
        return product;
    }

    product.id = m_table->item(row, 0)->text().toInt();
    product.name = m_table->item(row, 1)->text();
    product.sku = m_table->item(row, 2)->text();
    product.category = m_table->item(row, 3)->text();
    product.spec = m_table->item(row, 4)->text();
    product.unit = m_table->item(row, 5)->text();
    product.safetyStock = m_table->item(row, 6)->text().toInt();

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

    auto* nameEdit = new QLineEdit(product.name, &dialog);
    auto* skuEdit = new QLineEdit(product.sku, &dialog);
    auto* categoryEdit = new QLineEdit(product.category, &dialog);
    auto* specEdit = new QLineEdit(product.spec, &dialog);
    auto* unitEdit = new QLineEdit(product.unit, &dialog);
    auto* safetyStockSpin = new QSpinBox(&dialog);
    safetyStockSpin->setRange(0, 999999);
    safetyStockSpin->setValue(product.safetyStock);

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

    product.name = nameEdit->text().trimmed();
    product.sku = skuEdit->text().trimmed();
    product.category = categoryEdit->text().trimmed();
    product.spec = specEdit->text().trimmed();
    product.unit = unitEdit->text().trimmed();
    product.safetyStock = safetyStockSpin->value();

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
        QMessageBox::warning(this, "删除失败", "请先选择一条商品记录");
        return;
    }

    int result = QMessageBox::question(
        this,
        "确认删除",
        QString("确定要删除商品 [%1] 吗？").arg(product.name),
        QMessageBox::Yes | QMessageBox::No
        );

    if (result != QMessageBox::Yes) {
        return;
    }

    ProductDAO dao;
    QString error;

    if (!dao.remove(product.id, &error)) {
        QMessageBox::warning(this, "删除失败", error);
        return;
    }

    loadCategories();
    applyFilters();
    QMessageBox::information(this, "删除成功", "商品已删除");
}
