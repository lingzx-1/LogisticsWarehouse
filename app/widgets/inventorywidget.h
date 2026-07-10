#ifndef INVENTORYWIDGET_H
#define INVENTORYWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>

#include "../database/inventorydao.h"

class QLineEdit;

class InventoryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit InventoryWidget(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUi();
    void loadInventory();
    void refreshTable(const QList<InventoryItem>& records);
    void applyFilters();
    void exportCsv();


    QTableWidget* m_table;
    QLineEdit* m_searchEdit;
    QPushButton* m_refreshButton;
    QPushButton* m_exportButton;
};

#endif // INVENTORYWIDGET_H
