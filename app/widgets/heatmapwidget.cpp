#include "heatmapwidget.h"

#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QHash>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSizePolicy>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString areaFromLocation(const QString& location)
{
    const QString trimmed = location.trimmed();
    if (trimmed.isEmpty()) {
        return "未分区";
    }

    const int dashIndex = trimmed.indexOf('-');
    if (dashIndex > 0) {
        return trimmed.left(dashIndex);
    }

    return trimmed.left(1).toUpper();
}

QLabel* createLegendBadge(const QString& text, const QColor& color, QWidget* parent)
{
    auto* label = new QLabel(text, parent);
    label->setStyleSheet(QString(
        "QLabel {"
        "  color: #475569;"
        "  padding-left: 20px;"
        "  font-size: 12px;"
        "  border-left: 14px solid %1;"
        "}"
        ).arg(color.name()));
    return label;
}

} // namespace

HeatmapCanvas::HeatmapCanvas(QWidget *parent)
    : QWidget(parent)
    , m_popupLabel(new QLabel(this))
{
    setMinimumSize(980, 620);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    setMouseTracking(true);

    QFont popupFont = m_popupLabel->font();
    popupFont.setPointSize(14);
    popupFont.setBold(true);
    m_popupLabel->setFont(popupFont);
    m_popupLabel->setWordWrap(true);
    m_popupLabel->setMinimumWidth(300);
    m_popupLabel->setMaximumWidth(420);
    m_popupLabel->setMargin(12);
    m_popupLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_popupLabel->setStyleSheet(
        "QLabel {"
        "background: rgba(255, 255, 255, 235);"
        "border: 2px solid #2f6db5;"
        "border-radius: 6px;"
        "color: #1f2933;"
        "line-height: 150%;"
        "}");
    m_popupLabel->hide();
}

void HeatmapCanvas::setItems(const QVector<InventoryItem>& items)
{
    m_items = items;
    rebuildPhysicalLayout();
    setMinimumSize(980, 620);
    hideFloatingDetail();
    update();
}

QColor HeatmapCanvas::colorForValue(const InventoryItem& item) const
{
    if (item.quantity == 0) {
        return QColor("#fca5a5");
    }

    if (item.quantity <= item.safetyStock) {
        return QColor("#fecaca");
    }

    const double ratio = item.capacity > 0
                             ? qMin(1.0, static_cast<double>(item.quantity) / static_cast<double>(item.capacity))
                             : 0.0;

    const int red = 191 - static_cast<int>(154 * ratio);
    const int green = 219 - static_cast<int>(120 * ratio);
    const int blue = 254 - static_cast<int>(29 * ratio);
    return QColor(red, green, blue);
}

bool HeatmapCanvas::isWallCell(int row, int column, int rows, int columns) const
{
    return row == 0 || row == rows - 1 || column == 0 || column == columns - 1;
}

bool HeatmapCanvas::isAisleCell(int row, int column) const
{
    if (column == 9 || column == 10) {
        return true;
    }

    if (row == 4 || row == 8 || row == 12) {
        return true;
    }

    return false;
}

QString HeatmapCanvas::areaForCell(const QPoint& cell) const
{
    if (cell.x() <= 8) {
        return "A";
    }

    if (cell.y() <= 7) {
        return "B";
    }

    return "C";
}

QVector<QPoint> HeatmapCanvas::storageCells() const
{
    const int rows = 14;
    const int columns = 20;

    QVector<QPoint> cells;
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            if (!isWallCell(row, column, rows, columns) && !isAisleCell(row, column)) {
                cells.append(QPoint(column, row));
            }
        }
    }

    return cells;
}

void HeatmapCanvas::rebuildPhysicalLayout()
{
    const QVector<QPoint> cells = storageCells();
    m_cellItems = QVector<InventoryItem>(cells.size());

    QHash<QString, int> nextIndexByArea;
    nextIndexByArea.insert("A", 0);
    nextIndexByArea.insert("B", 0);
    nextIndexByArea.insert("C", 0);

    auto placeItem = [&](const InventoryItem& item, const QString& area) {
        int startIndex = nextIndexByArea.value(area, 0);
        for (int index = startIndex; index < cells.size(); ++index) {
            if (areaForCell(cells.at(index)) != area || m_cellItems.at(index).id > 0) {
                continue;
            }

            m_cellItems[index] = item;
            nextIndexByArea[area] = index + 1;
            return true;
        }
        return false;
    };

    for (const InventoryItem& item : m_items) {
        QString area = areaFromLocation(item.location).left(1).toUpper();
        if (area != "A" && area != "B" && area != "C") {
            area = "C";
        }

        if (!placeItem(item, area)) {
            placeItem(item, "C");
        }
    }
}

int HeatmapCanvas::storageIndexAt(const QPoint& position) const
{
    const int rows = 14;
    const int columns = 20;
    const int margin = 22;
    const int legendHeight = 54;
    const int gridWidth = width() - margin * 2;
    const int cellSize = qMax(28, qMin(gridWidth / columns, (height() - margin * 2 - legendHeight) / rows));
    const int gridActualWidth = cellSize * columns;
    const int gridActualHeight = cellSize * rows;
    const int startX = margin + qMax(0, (gridWidth - gridActualWidth) / 2);
    const int startY = margin;

    if (position.x() < startX || position.x() >= startX + gridActualWidth
        || position.y() < startY || position.y() >= startY + gridActualHeight) {
        return -1;
    }

    const int column = (position.x() - startX) / cellSize;
    const int row = (position.y() - startY) / cellSize;

    if (row < 0 || row >= rows || column < 0 || column >= columns) {
        return -1;
    }

    return storageCells().indexOf(QPoint(column, row));
}

void HeatmapCanvas::mouseMoveEvent(QMouseEvent* event)
{
    const int index = storageIndexAt(event->pos());

    if (index < 0) {
        hideFloatingDetail();
        return;
    }

    if (index < m_cellItems.size() && m_cellItems.at(index).id > 0) {
        const InventoryItem& item = m_cellItems.at(index);
        const QString status = item.quantity == 0
                                   ? "空库位"
                                   : (item.quantity <= item.safetyStock ? "低库存风险" : "库存正常");
        showFloatingDetail(
            QString("库区：%1 区\n库位：%2\n商品：%3\nSKU：%4\n库存：%5 / %6\n利用率：%7%\n安全库存：%8\n状态：%9\n提示：点击可跳转库存筛选")
                .arg(areaForCell(storageCells().at(index)))
                .arg(item.location, item.productName, item.sku)
                .arg(item.quantity)
                .arg(item.capacity)
                .arg(item.utilizationPercent())
                .arg(item.safetyStock)
                .arg(status),
            event->pos());
    } else {
        const QPoint cell = storageCells().at(index);
        showFloatingDetail(
            QString("库区：%1 区\n模拟库位：R%2-C%3\n状态：空库位\n库存：0\n建议：待分配或补货")
                .arg(areaForCell(cell))
                .arg(cell.y() + 1, 2, 10, QChar('0'))
                .arg(cell.x() + 1, 2, 10, QChar('0')),
            event->pos());
    }
}

void HeatmapCanvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    const int index = storageIndexAt(event->pos());
    if (index >= 0 && index < m_cellItems.size() && m_cellItems.at(index).id > 0) {
        emit locationClicked(m_cellItems.at(index).location);
        return;
    }

    QWidget::mousePressEvent(event);
}

void HeatmapCanvas::leaveEvent(QEvent* event)
{
    Q_UNUSED(event);
    hideFloatingDetail();
}

void HeatmapCanvas::showFloatingDetail(const QString& detail, const QPoint& position)
{
    m_popupLabel->setText(detail);
    m_popupLabel->adjustSize();

    const QSize popupSize = m_popupLabel->size();
    int x = position.x() + 18;
    int y = position.y() + 18;

    if (x + popupSize.width() > width()) {
        x = position.x() - popupSize.width() - 18;
    }
    if (y + popupSize.height() > height()) {
        y = position.y() - popupSize.height() - 18;
    }

    m_popupLabel->move(qMax(8, x), qMax(8, y));
    m_popupLabel->show();
    m_popupLabel->raise();
}

void HeatmapCanvas::hideFloatingDetail()
{
    m_popupLabel->hide();
}

void HeatmapCanvas::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#f8fafc"));

    const int rows = 14;
    const int columns = 20;
    const int margin = 22;
    const int legendHeight = 54;
    const int gridWidth = width() - margin * 2;
    const int cellSize = qMax(28, qMin(gridWidth / columns, (height() - margin * 2 - legendHeight) / rows));
    const int gridActualWidth = cellSize * columns;
    const int gridActualHeight = cellSize * rows;
    const int startX = margin + qMax(0, (gridWidth - gridActualWidth) / 2);
    const int startY = margin;

    const QVector<QPoint> cells = storageCells();
    auto cellRect = [&](const QPoint& point) {
        return QRect(startX + point.x() * cellSize,
                     startY + point.y() * cellSize,
                     cellSize,
                     cellSize);
    };

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const QRect cell(startX + column * cellSize, startY + row * cellSize, cellSize, cellSize);

            QColor fillColor("#fca5a5");
            if (isWallCell(row, column, rows, columns)) {
                fillColor = QColor("#94a3b8");
            } else if (isAisleCell(row, column)) {
                fillColor = QColor("#ffffff");
            }

            painter.setPen(isAisleCell(row, column) ? QColor("#e2e8f0") : QColor("#dbeafe"));
            painter.setBrush(fillColor);
            painter.drawRoundedRect(cell.adjusted(1, 1, -1, -1), 5, 5);
        }
    }

    QFont valueFont = painter.font();
    valueFont.setPointSize(qMax(7, cellSize / 5));
    valueFont.setBold(true);
    painter.setFont(valueFont);

    for (int index = 0; index < cells.size(); ++index) {
        const QPoint point = cells.at(index);
        const QRect cell = cellRect(point);
        const bool hasItem = index < m_cellItems.size() && m_cellItems.at(index).id > 0;
        const InventoryItem item = hasItem ? m_cellItems.at(index) : InventoryItem();
        const QColor fillColor = hasItem ? colorForValue(item) : QColor("#fca5a5");

        painter.setPen(QColor("#dbeafe"));
        painter.setBrush(fillColor);
        painter.drawRoundedRect(cell.adjusted(1, 1, -1, -1), 5, 5);

        const QColor textColor = !hasItem || item.quantity <= item.safetyStock
                                     ? QColor("#7f1d1d")
                                     : (item.utilizationPercent() > 55 ? Qt::white : QColor("#1e3a8a"));
        painter.setPen(textColor);
        painter.drawText(cell, Qt::AlignCenter, hasItem ? QString::number(item.quantity) : "0");
    }

    auto drawZone = [&](const QRect& zoneRect, const QString& label, const QColor& color) {
        QPen zonePen(color);
        zonePen.setWidth(2);
        zonePen.setStyle(Qt::DashLine);
        painter.setPen(zonePen);
        painter.setBrush(QColor(color.red(), color.green(), color.blue(), 16));
        painter.drawRoundedRect(zoneRect.adjusted(2, 2, -2, -2), 10, 10);

        QFont zoneFont = painter.font();
        zoneFont.setPointSize(qMax(10, cellSize / 4));
        zoneFont.setBold(true);
        painter.setFont(zoneFont);

        const int labelWidth = qMin(zoneRect.width() - 16, qMax(170, cellSize * 4));
        const int labelHeight = qMax(24, cellSize / 2);
        QRect labelRect(zoneRect.left() + 10,
                        qMax(startY + 4, zoneRect.top() - labelHeight - 4),
                        labelWidth,
                        labelHeight);
        if (labelRect.right() > zoneRect.right() - 10) {
            labelRect.moveRight(zoneRect.right() - 10);
        }

        painter.setPen(QPen(color, 1));
        painter.setBrush(QColor(255, 255, 255, 235));
        painter.drawRoundedRect(labelRect, 7, 7);
        painter.setPen(color);
        painter.drawText(labelRect.adjusted(10, 0, -10, 0), Qt::AlignVCenter | Qt::AlignLeft, label);
        painter.setFont(valueFont);
    };

    drawZone(QRect(startX + cellSize, startY + cellSize,
                   cellSize * 8, cellSize * (rows - 2)),
             "A区  入库暂存 / 高频货架", QColor("#2563eb"));
    drawZone(QRect(startX + cellSize * 11, startY + cellSize,
                   cellSize * 8, cellSize * 7),
             "B区  拣选货架", QColor("#0f766e"));
    drawZone(QRect(startX + cellSize * 11, startY + cellSize * 9,
                   cellSize * 8, cellSize * 4),
             "C区  备货 / 异常处理", QColor("#ea580c"));

    const QRect legendRect(startX + 50, startY + gridActualHeight + 22, 260, 14);
    QLinearGradient gradient(legendRect.topLeft(), legendRect.topRight());
    gradient.setColorAt(0.0, QColor(196, 222, 252));
    gradient.setColorAt(1.0, QColor(21, 88, 172));
    painter.setPen(QColor(120, 120, 120));
    painter.setBrush(gradient);
    painter.drawRect(legendRect);
    painter.drawText(legendRect.adjusted(-50, -3, -legendRect.width() - 8, 4), Qt::AlignRight, "低活跃");
    painter.drawText(legendRect.adjusted(legendRect.width() + 8, -3, 70, 4), Qt::AlignLeft, "高活跃");

    const QRect emptyLegendRect(startX + gridActualWidth - 142, startY + gridActualHeight + 18, 18, 18);
    painter.setPen(QColor(120, 120, 120));
    painter.setBrush(QColor("#fca5a5"));
    painter.drawRect(emptyLegendRect);
    painter.drawText(emptyLegendRect.adjusted(26, -2, 116, 2), Qt::AlignLeft | Qt::AlignVCenter, "空/低库存");
}

HeatmapWidget::HeatmapWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void HeatmapWidget::setupUi()
{
    setObjectName("heatmapRoot");
    setStyleSheet(
        "QWidget#heatmapRoot { background: #f8fafc; }"
        "QLabel#heatmapTitle { color: #1e293b; font-size: 22px; font-weight: 800; }"
        "QLabel#heatmapHint { color: #64748b; font-size: 13px; line-height: 150%; }"
        "QLabel#heatmapStat {"
        "  color: #334155;"
        "  background: #ffffff;"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 8px;"
        "  padding: 8px 12px;"
        "  font-weight: 700;"
        "}"
        "QComboBox {"
        "  min-height: 36px;"
        "  padding: 4px 12px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #1e293b;"
        "}"
        "QComboBox:hover { border-color: #93c5fd; }"
        "QComboBox:focus { border-color: #2563eb; }"
        "QPushButton#primaryButton {"
        "  min-height: 36px;"
        "  padding: 5px 16px;"
        "  border-radius: 8px;"
        "  color: #ffffff;"
        "  background: #2563eb;"
        "  border: 1px solid #2563eb;"
        "  font-weight: 700;"
        "}"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QScrollArea#heatmapScroll {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "}"
        "QScrollBar:vertical { width: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QScrollBar:horizontal { height: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:horizontal { background: #cbd5e1; border-radius: 4px; min-width: 28px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }"
        );

    auto* titleLabel = new QLabel("仓储活动热力图", this);
    titleLabel->setObjectName("heatmapTitle");

    m_refreshButton = new QPushButton("刷新热力图", this);
    m_refreshButton->setObjectName("primaryButton");
    m_areaFilterCombo = new QComboBox(this);
    m_areaFilterCombo->addItem("全部库区");
    m_areaFilterCombo->setMinimumWidth(150);

    auto* topLayout = new QHBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(12);
    topLayout->addWidget(titleLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_areaFilterCombo);
    topLayout->addWidget(m_refreshButton);

    m_totalLocationLabel = new QLabel("库位数：0", this);
    m_totalQuantityLabel = new QLabel("总库存：0", this);
    m_maxQuantityLabel = new QLabel("最高库存：0", this);
    m_averageQuantityLabel = new QLabel("平均库存：0", this);
    m_utilizationLabel = new QLabel("库位利用率：0%", this);
    m_lowStockLabel = new QLabel("低库存：0", this);
    for (QLabel* label : {m_totalLocationLabel, m_totalQuantityLabel, m_maxQuantityLabel,
                          m_averageQuantityLabel, m_utilizationLabel, m_lowStockLabel}) {
        label->setObjectName("heatmapStat");
    }

    auto* hintLabel = new QLabel("库位库存分布实时快照。悬浮查看详情，点击已有库位可跳转到库存管理并筛选该库位。", this);
    hintLabel->setObjectName("heatmapHint");
    hintLabel->setWordWrap(true);

    auto* statsLayout = new QGridLayout;
    statsLayout->setHorizontalSpacing(10);
    statsLayout->setVerticalSpacing(8);
    statsLayout->addWidget(m_totalLocationLabel, 0, 0);
    statsLayout->addWidget(m_totalQuantityLabel, 0, 1);
    statsLayout->addWidget(m_maxQuantityLabel, 0, 2);
    statsLayout->addWidget(m_averageQuantityLabel, 1, 0);
    statsLayout->addWidget(m_utilizationLabel, 1, 1);
    statsLayout->addWidget(m_lowStockLabel, 1, 2);

    auto* legendLayout = new QHBoxLayout;
    legendLayout->setSpacing(14);
    legendLayout->addWidget(createLegendBadge("低利用率", QColor("#bfdbfe"), this));
    legendLayout->addWidget(createLegendBadge("高利用率", QColor("#2563eb"), this));
    legendLayout->addWidget(createLegendBadge("低库存", QColor("#fecaca"), this));
    legendLayout->addWidget(createLegendBadge("空库位", QColor("#fca5a5"), this));
    legendLayout->addWidget(createLegendBadge("通道", QColor("#ffffff"), this));
    legendLayout->addWidget(createLegendBadge("边界", QColor("#94a3b8"), this));
    legendLayout->addStretch();

    m_canvas = new HeatmapCanvas(this);
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setObjectName("heatmapScroll");
    scrollArea->setWidget(m_canvas);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(12);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(statsLayout);
    mainLayout->addLayout(legendLayout);
    mainLayout->addWidget(hintLabel);
    mainLayout->addWidget(scrollArea);

    setLayout(mainLayout);

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        refreshData();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新热力图");
            m_refreshButton->setEnabled(true);
        });
    });
    connect(m_areaFilterCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyAreaFilter();
    });
    connect(m_canvas, &HeatmapCanvas::locationClicked, this, [this](const QString& location) {
        emit locationClicked(location);
    });
}

void HeatmapWidget::refreshData()
{
    InventoryDAO dao;
    QVector<InventoryItem> items = dao.findAll();

    std::sort(items.begin(), items.end(), [](const InventoryItem& left, const InventoryItem& right) {
        return left.location < right.location;
    });

    m_allItems = items;
    refreshAreaFilter(m_allItems);
    applyAreaFilter();
}

void HeatmapWidget::refreshAreaFilter(const QVector<InventoryItem>& items)
{
    if (!m_areaFilterCombo) {
        return;
    }

    const QString current = m_areaFilterCombo->currentText();
    QSet<QString> seen;
    QStringList areas;
    for (const InventoryItem& item : items) {
        const QString area = areaFromLocation(item.location);
        if (seen.contains(area)) {
            continue;
        }
        seen.insert(area);
        areas << area;
    }
    areas.sort();

    m_areaFilterCombo->blockSignals(true);
    m_areaFilterCombo->clear();
    m_areaFilterCombo->addItem("全部库区");
    m_areaFilterCombo->addItems(areas);
    const int index = m_areaFilterCombo->findText(current);
    m_areaFilterCombo->setCurrentIndex(index >= 0 ? index : 0);
    m_areaFilterCombo->blockSignals(false);
}

void HeatmapWidget::applyAreaFilter()
{
    QVector<InventoryItem> items;
    const QString selectedArea = m_areaFilterCombo ? m_areaFilterCombo->currentText() : "全部库区";

    for (const InventoryItem& item : m_allItems) {
        if (selectedArea != "全部库区" && areaFromLocation(item.location) != selectedArea) {
            continue;
        }
        items.append(item);
    }

    int maxQuantity = 0;
    int totalQuantity = 0;
    int totalCapacity = 0;
    int lowStockCount = 0;
    int totalStorageCells = 0;

    const int rows = 14;
    const int columns = 20;
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const bool wallCell = row == 0 || row == rows - 1 || column == 0 || column == columns - 1;
            const bool aisleCell = column == 9 || column == 10 || row == 4 || row == 8 || row == 12;
            if (!wallCell && !aisleCell) {
                ++totalStorageCells;
            }
        }
    }

    for (const InventoryItem& item : items) {
        maxQuantity = qMax(maxQuantity, item.quantity);
        totalQuantity += item.quantity;
        totalCapacity += item.capacity;
        if (item.quantity <= item.safetyStock) {
            ++lowStockCount;
        }
    }

    const int averageQuantity = items.isEmpty() ? 0 : totalQuantity / items.size();
    const int locationUtilization = totalStorageCells == 0
                                ? 0
                                : qMin(100, static_cast<int>(items.size() * 100.0 / totalStorageCells + 0.5));
    const int capacityUtilization = totalCapacity == 0
                                        ? 0
                                        : qMin(100, static_cast<int>(totalQuantity * 100.0 / totalCapacity + 0.5));

    m_totalLocationLabel->setText(QString("已用库位：%1/%2").arg(items.size()).arg(totalStorageCells));
    m_totalQuantityLabel->setText(QString("总库存：%1").arg(totalQuantity));
    m_maxQuantityLabel->setText(QString("最高库存：%1").arg(maxQuantity));
    m_averageQuantityLabel->setText(QString("平均库存：%1").arg(averageQuantity));
    m_utilizationLabel->setText(QString("库位利用率：%1% / 容量利用率：%2%").arg(locationUtilization).arg(capacityUtilization));
    m_lowStockLabel->setText(QString("低库存：%1").arg(lowStockCount));
    m_canvas->setItems(items);
}
