#ifndef INVENTORYWIDGET_H
#define INVENTORYWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>

#include "../database/inventorydao.h"

class QLineEdit;
class QEvent;

class InventoryWidget : public QWidget
{
    Q_OBJECT

public:
    explicit InventoryWidget(QWidget *parent = nullptr);
    void refreshData();
    void showLowStockOnly();
    void showLocation(const QString& location);


private:
    void setupUi();
    void loadInventory();
    void refreshTable(const QList<InventoryItem>& records);
    void refreshRowStyle(int row, bool hovered = false);
    void applyFilters();
    void exportCsv();

    QTableWidget* m_table;
    QLineEdit* m_searchEdit;
    QPushButton* m_refreshButton;
    QPushButton* m_exportButton;
    QPushButton* m_lowStockButton;

    bool m_lowStockOnly;
    int m_hoveredRow = -1;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // INVENTORYWIDGET_H
