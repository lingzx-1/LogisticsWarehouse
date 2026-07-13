#ifndef HEATMAPWIDGET_H
#define HEATMAPWIDGET_H

#include "../database/inventorydao.h"

#include <QColor>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

class QComboBox;
class QEvent;
class QMouseEvent;

class HeatmapCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit HeatmapCanvas(QWidget *parent = nullptr);
    void setItems(const QVector<InventoryItem>& items);

signals:
    void locationClicked(const QString& location);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QColor colorForValue(const InventoryItem& item) const;
    bool isWallCell(int row, int column, int rows, int columns) const;
    bool isAisleCell(int row, int column) const;
    QString areaForCell(const QPoint& cell) const;
    QVector<QPoint> storageCells() const;
    void rebuildPhysicalLayout();
    int storageIndexAt(const QPoint& position) const;
    void showFloatingDetail(const QString& detail, const QPoint& position);
    void hideFloatingDetail();
    QVector<InventoryItem> m_items;
    QVector<InventoryItem> m_cellItems;
    QLabel* m_popupLabel;
};

class HeatmapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit HeatmapWidget(QWidget *parent = nullptr);
    void refreshData();

signals:
    void locationClicked(const QString& location);

private:
    void setupUi();
    void applyAreaFilter();
    void refreshAreaFilter(const QVector<InventoryItem>& items);

    HeatmapCanvas* m_canvas;
    QComboBox* m_areaFilterCombo;
    QLabel* m_totalLocationLabel;
    QLabel* m_totalQuantityLabel;
    QLabel* m_maxQuantityLabel;
    QLabel* m_averageQuantityLabel;
    QLabel* m_utilizationLabel;
    QLabel* m_lowStockLabel;
    QPushButton* m_refreshButton;
    QVector<InventoryItem> m_allItems;
};

#endif // HEATMAPWIDGET_H
