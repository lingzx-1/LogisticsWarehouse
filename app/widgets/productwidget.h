#ifndef PRODUCTWIDGET_H
#define PRODUCTWIDGET_H

#include "../database/productdao.h"

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>

class ProductWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ProductWidget(QWidget *parent = nullptr);

private:
    void setupUi();
    void loadProducts();
    void refreshTable(const QList<ProductRecord>& products);
    void loadCategories();
    void applyFilters();
    void showAddDialog();
    void showEditDialog();
    void deleteSelectedProduct();
    ProductRecord selectedProduct() const;

    QLineEdit* m_searchEdit;
    QComboBox* m_categoryCombo;
    QPushButton* m_addButton;
    QTableWidget* m_table;
    QPushButton* m_editButton;
    QPushButton* m_deleteButton;
    QPushButton* m_refreshButton;
};

#endif // PRODUCTWIDGET_H
