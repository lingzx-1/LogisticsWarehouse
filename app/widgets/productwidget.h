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
    void setPermissionRole(const QString& role);

private:
    void setupUi();
    void loadProducts();
    void refreshTable(const QList<ProductRecord>& products);
    void refreshRowStyle(int row, bool hovered = false);
    void loadCategories();
    void applyFilters();
    void showAddDialog();
    void showEditDialog();
    void deleteSelectedProduct();
    void exportCsv();
    ProductRecord selectedProduct() const;

    QLineEdit* m_searchEdit;
    QComboBox* m_categoryCombo;
    QComboBox* m_statusCombo;
    QPushButton* m_addButton;
    QTableWidget* m_table;
    QPushButton* m_editButton;
    QPushButton* m_deleteButton;
    QPushButton* m_refreshButton;
    QPushButton* m_exportButton;
    int m_hoveredRow = -1;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // PRODUCTWIDGET_H
