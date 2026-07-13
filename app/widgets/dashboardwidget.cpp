#include "dashboardwidget.h"
#include "uikit.h"
#include "../database/dashboarddao.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QFont>
#include <QEvent>
#include <QGraphicsDropShadowEffect>
#include <QHeaderView>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QSizePolicy>
#include <QStyle>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QToolButton>

namespace {

enum class DashboardIconType
{
    Product,
    Inventory,
    Warning,
    Operation
};

QIcon makeDashboardIcon(DashboardIconType type, const QColor& color)
{
    QPixmap pixmap(34, 34);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(color, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (type) {
    case DashboardIconType::Product:
        painter.drawRoundedRect(QRectF(7, 10, 20, 17), 3, 3);
        painter.drawLine(QPointF(7, 14), QPointF(17, 19));
        painter.drawLine(QPointF(27, 14), QPointF(17, 19));
        painter.drawLine(QPointF(17, 19), QPointF(17, 27));
        painter.drawLine(QPointF(11, 8), QPointF(17, 5));
        painter.drawLine(QPointF(17, 5), QPointF(23, 8));
        break;
    case DashboardIconType::Inventory:
        painter.drawRoundedRect(QRectF(7, 7, 20, 20), 3, 3);
        painter.drawLine(QPointF(12, 13), QPointF(22, 13));
        painter.drawLine(QPointF(12, 18), QPointF(22, 18));
        painter.drawLine(QPointF(12, 23), QPointF(19, 23));
        break;
    case DashboardIconType::Warning:
        painter.drawPath([] {
            QPainterPath path;
            path.moveTo(17, 5);
            path.lineTo(29, 27);
            path.lineTo(5, 27);
            path.closeSubpath();
            return path;
        }());
        painter.drawLine(QPointF(17, 13), QPointF(17, 20));
        painter.drawPoint(QPointF(17, 24));
        break;
    case DashboardIconType::Operation:
        painter.drawEllipse(QRectF(8, 8, 18, 18));
        painter.drawLine(QPointF(17, 6), QPointF(17, 10));
        painter.drawLine(QPointF(17, 24), QPointF(17, 28));
        painter.drawLine(QPointF(6, 17), QPointF(10, 17));
        painter.drawLine(QPointF(24, 17), QPointF(28, 17));
        painter.drawLine(QPointF(17, 17), QPointF(22, 13));
        break;
    }

    return QIcon(pixmap);
}

} // namespace

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void DashboardWidget::setupUi()
{
    setObjectName("dashboardRoot");
    setStyleSheet(
        "QWidget#dashboardRoot { background: #f8fafc; }"
        "QLabel#dashboardTitle { color: #1e293b; font-size: 22px; font-weight: 700; }"
        "QLabel#dashboardHint { color: #94a3b8; font-size: 13px; }"
        "QPushButton#dashboardRefresh {"
        "  min-height: 34px;"
        "  padding: 6px 16px;"
        "  border: 1px solid #2563eb;"
        "  border-radius: 8px;"
        "  background: #2563eb;"
        "  color: #ffffff;"
        "  font-weight: 600;"
        "}"
        "QPushButton#dashboardRefresh:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QFrame#statCard, QFrame#warningStatCard {"
        "  border-radius: 12px;"
        "  border: 1px solid #e2e8f0;"
        "  background: #ffffff;"
        "}"
        "QFrame#statCard:hover { border-color: #bfdbfe; background: #f8fbff; }"
        "QFrame#warningStatCard { border-color: #fed7aa; background: #fff7ed; }"
        "QFrame#warningStatCard:hover { border-color: #fb923c; background: #ffedd5; }"
        "QFrame#riskPanel {"
        "  border-radius: 12px;"
        "  border: 1px solid #bfdbfe;"
        "  background: #eff6ff;"
        "}"
        "QFrame#riskPanel[warning=\"true\"] { border-color: #fed7aa; background: #fff7ed; }"
        "QLabel#riskTitle { color: #1e3a8a; font-size: 15px; font-weight: 900; }"
        "QLabel#riskTitle[warning=\"true\"] { color: #c2410c; }"
        "QLabel#riskDetail { color: #475569; font-size: 13px; }"
        "QToolButton#riskCloseButton {"
        "  min-width: 26px;"
        "  max-width: 26px;"
        "  min-height: 26px;"
        "  max-height: 26px;"
        "  border: none;"
        "  border-radius: 13px;"
        "  background: transparent;"
        "  color: #64748b;"
        "  font-size: 18px;"
        "  font-weight: 700;"
        "}"
        "QToolButton#riskCloseButton:hover { background: rgba(100, 116, 139, 28); color: #334155; }"
        "QToolButton#riskCloseButton:pressed { background: rgba(100, 116, 139, 42); }"
        "QLabel#statIcon {"
        "  border-radius: 12px;"
        "  background: #eff6ff;"
        "}"
        "QLabel#warningStatIcon {"
        "  border-radius: 12px;"
        "  background: #ffedd5;"
        "}"
        "QLabel#statTitle { color: #64748b; font-size: 13px; font-weight: 600; }"
        "QLabel#statValue { color: #2563eb; font-size: 30px; font-weight: 800; }"
        "QLabel#warningStatValue { color: #ea580c; font-size: 30px; font-weight: 800; }"
        "QLabel#sectionTitle { color: #1e293b; font-size: 16px; font-weight: 700; }"
        "QTableWidget#recentLogTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#recentLogTable::item { padding: 8px 10px; border: none; }"
        "QTableWidget#recentLogTable::item:hover { background: #eff6ff; }"
        "QHeaderView::section {"
        "  padding: 9px 10px;"
        "  border: none;"
        "  border-right: 1px solid #dbeafe;"
        "  background: #eff6ff;"
        "  color: #334155;"
        "  font-weight: 700;"
        "}"
        "QScrollBar:vertical { width: 8px; background: #f8fafc; margin: 2px; }"
        "QScrollBar::handle:vertical { background: #cbd5e1; border-radius: 4px; min-height: 28px; }"
        "QScrollBar::handle:vertical:hover { background: #94a3b8; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        );

    auto* titleLabel = new QLabel("仓储系统首页概览", this);
    titleLabel->setObjectName("dashboardTitle");

    auto* hintLabel = new QLabel("实时汇总商品、库存预警与最近出入库操作", this);
    hintLabel->setObjectName("dashboardHint");

    m_refreshButton = new QPushButton("刷新统计", this);
    m_refreshButton->setObjectName("dashboardRefresh");

    auto* titleBlockLayout = new QVBoxLayout;
    titleBlockLayout->setSpacing(4);
    titleBlockLayout->addWidget(titleLabel);
    titleBlockLayout->addWidget(hintLabel);

    auto* topLayout = new QHBoxLayout;
    topLayout->addLayout(titleBlockLayout);
    topLayout->addStretch();
    topLayout->addWidget(m_refreshButton);

    m_productCountLabel = createValueLabel();
    m_totalInventoryLabel = createValueLabel();
    m_lowStockCountLabel = createValueLabel();
    m_todayLogCountLabel = createValueLabel();

    m_lowStockCountLabel->setCursor(Qt::PointingHandCursor);
    m_lowStockCountLabel->setToolTip("点击查看低库存商品");
    m_lowStockCountLabel->installEventFilter(this);

    auto* gridLayout = new QGridLayout;
    gridLayout->setSpacing(16);

    auto* productCard = createStatCard(
        "商品总数",
        m_productCountLabel,
        makeDashboardIcon(DashboardIconType::Product, QColor("#2563eb"))
        );
    auto* inventoryCard = createStatCard(
        "库存总数",
        m_totalInventoryLabel,
        makeDashboardIcon(DashboardIconType::Inventory, QColor("#2563eb"))
        );
    m_lowStockCard = createStatCard(
        "低库存商品",
        m_lowStockCountLabel,
        makeDashboardIcon(DashboardIconType::Warning, QColor("#ea580c")),
        true
        );
    m_lowStockCard->setCursor(Qt::PointingHandCursor);
    m_lowStockCard->setToolTip("点击查看低库存商品");
    m_lowStockCard->installEventFilter(this);
    auto* logCard = createStatCard(
        "今日操作次数",
        m_todayLogCountLabel,
        makeDashboardIcon(DashboardIconType::Operation, QColor("#2563eb"))
        );

    gridLayout->addWidget(productCard, 0, 0);
    gridLayout->addWidget(inventoryCard, 0, 1);
    gridLayout->addWidget(m_lowStockCard, 0, 2);
    gridLayout->addWidget(logCard, 0, 3);

    m_riskPanel = createRiskPanel();
    m_riskPanel->installEventFilter(this);

    auto* recentTitleLabel = createTitleLabel("最近出入库记录");
    m_recentLogTable = new QTableWidget(this);
    m_recentLogTable->setObjectName("recentLogTable");
    m_recentLogTable->setColumnCount(6);
    m_recentLogTable->setHorizontalHeaderLabels({"时间", "商品", "操作", "数量", "库位", "操作人"});
    m_recentLogTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_recentLogTable->horizontalHeader()->setHighlightSections(false);
    m_recentLogTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_recentLogTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_recentLogTable->setAlternatingRowColors(true);
    m_recentLogTable->verticalHeader()->setVisible(false);
    m_recentLogTable->verticalHeader()->setDefaultSectionSize(42);
    m_recentLogTable->setShowGrid(false);
    m_recentLogTable->setMouseTracking(true);
    m_recentLogTable->setMinimumHeight(280);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 22, 24, 24);
    mainLayout->setSpacing(18);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(gridLayout);
    mainLayout->addWidget(m_riskPanel);
    mainLayout->addSpacing(4);
    mainLayout->addWidget(recentTitleLabel);
    mainLayout->addWidget(m_recentLogTable);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        refreshData();
    });
}

QFrame* DashboardWidget::createStatCard(const QString& title, QLabel* valueLabel, const QIcon& icon, bool warning)
{
    auto* card = new QFrame(this);
    card->setObjectName(warning ? "warningStatCard" : "statCard");
    card->setMinimumHeight(118);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(22);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(15, 23, 42, warning ? 18 : 14));
    card->setGraphicsEffect(shadow);

    auto* iconLabel = new QLabel(card);
    iconLabel->setObjectName(warning ? "warningStatIcon" : "statIcon");
    iconLabel->setFixedSize(46, 46);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(icon.pixmap(28, 28));

    auto* titleLabel = new QLabel(title, card);
    titleLabel->setObjectName("statTitle");

    valueLabel->setObjectName(warning ? "warningStatValue" : "statValue");

    auto* textLayout = new QVBoxLayout;
    textLayout->setSpacing(4);
    textLayout->addWidget(titleLabel);
    textLayout->addWidget(valueLabel);

    auto* cardLayout = new QHBoxLayout(card);
    cardLayout->setContentsMargins(18, 16, 18, 16);
    cardLayout->setSpacing(14);
    cardLayout->addWidget(iconLabel);
    cardLayout->addLayout(textLayout, 1);

    return card;
}

QFrame* DashboardWidget::createRiskPanel()
{
    auto* panel = new QFrame(this);
    panel->setObjectName("riskPanel");
    panel->setCursor(Qt::PointingHandCursor);
    panel->setToolTip("点击查看低库存记录");

    auto* iconLabel = new QLabel(panel);
    iconLabel->setFixedSize(36, 36);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setPixmap(makeDashboardIcon(DashboardIconType::Warning, QColor("#2563eb")).pixmap(24, 24));

    m_riskTitleLabel = new QLabel("今日仓储状态平稳", panel);
    m_riskTitleLabel->setObjectName("riskTitle");

    m_riskDetailLabel = new QLabel("暂无低库存风险，库存业务可以正常推进。", panel);
    m_riskDetailLabel->setObjectName("riskDetail");
    m_riskDetailLabel->setWordWrap(true);

    auto* textLayout = new QVBoxLayout;
    textLayout->setSpacing(3);
    textLayout->addWidget(m_riskTitleLabel);
    textLayout->addWidget(m_riskDetailLabel);

    m_riskCloseButton = new QToolButton(panel);
    m_riskCloseButton->setObjectName("riskCloseButton");
    m_riskCloseButton->setText("×");
    m_riskCloseButton->setCursor(Qt::PointingHandCursor);
    m_riskCloseButton->setToolTip("关闭提示");

    auto* layout = new QHBoxLayout(panel);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(12);
    layout->addWidget(iconLabel);
    layout->addLayout(textLayout, 1);
    layout->addWidget(m_riskCloseButton, 0, Qt::AlignVCenter);

    connect(m_riskCloseButton, &QToolButton::clicked, this, [this]() {
        m_riskDismissed = true;
        if (m_riskPanel) {
            m_riskPanel->hide();
        }
    });

    auto* shadow = new QGraphicsDropShadowEffect(panel);
    shadow->setBlurRadius(18);
    shadow->setOffset(0, 4);
    shadow->setColor(QColor(15, 23, 42, 10));
    panel->setGraphicsEffect(shadow);

    return panel;
}

QLabel* DashboardWidget::createTitleLabel(const QString& text)
{
    auto* label = new QLabel(text, this);
    label->setObjectName("sectionTitle");
    return label;
}

QLabel* DashboardWidget::createValueLabel()
{
    auto* label = new QLabel("0", this);
    label->setObjectName("statValue");
    return label;
}

void DashboardWidget::refreshData()
{
    DashboardDAO dao;
    DashboardStats stats = dao.getStats();

    m_productCountLabel->setText(QString::number(stats.productCount));
    m_totalInventoryLabel->setText(QString::number(stats.totalInventory));
    m_lowStockCountLabel->setText(QString::number(stats.lowStockCount));
    m_todayLogCountLabel->setText(QString::number(stats.todayLogCount));

    const bool hasRisk = stats.lowStockCount > 0;
    if (m_riskPanel && m_riskTitleLabel && m_riskDetailLabel) {
        if (!m_riskDismissed) {
            m_riskPanel->show();
        }
        m_riskPanel->setProperty("warning", hasRisk);
        m_riskTitleLabel->setProperty("warning", hasRisk);
        m_riskTitleLabel->setText(hasRisk ? "发现低库存风险" : "今日仓储状态平稳");
        m_riskDetailLabel->setText(
            hasRisk
                ? QString("当前有 %1 条低库存记录，建议优先进入库存管理查看并安排补货。").arg(stats.lowStockCount)
                : "暂无低库存风险，库存业务可以正常推进。"
            );
        m_riskPanel->style()->unpolish(m_riskPanel);
        m_riskPanel->style()->polish(m_riskPanel);
        m_riskTitleLabel->style()->unpolish(m_riskTitleLabel);
        m_riskTitleLabel->style()->polish(m_riskTitleLabel);
    }

    refreshRecentLogs();
}

void DashboardWidget::refreshRecentLogs()
{
    DashboardDAO dao;
    const QVector<DashboardRecentLog> logs = dao.recentLogs();

    m_recentLogTable->clearSpans();
    m_recentLogTable->setRowCount(logs.size());
    if (logs.isEmpty()) {
        UiKit::showEmptyRow(m_recentLogTable, "暂无最近出入库记录");
        return;
    }

    for (int row = 0; row < logs.size(); ++row) {
        const DashboardRecentLog& log = logs.at(row);
        const QStringList values = {
            log.createdAt,
            log.productName,
            log.action,
            QString::number(log.quantity),
            log.location,
            log.operatorName
        };

        for (int col = 0; col < values.size(); ++col) {
            auto* item = new QTableWidgetItem(values.at(col));
            item->setToolTip(values.at(col));
            item->setTextAlignment(col == 3 ? Qt::AlignCenter : Qt::AlignVCenter | Qt::AlignLeft);

            if (col == 2) {
                QFont actionFont = item->font();
                actionFont.setBold(true);
                item->setFont(actionFont);
                if (log.action.contains("入库")) {
                    item->setForeground(QBrush(QColor("#2563eb")));
                    item->setBackground(QBrush(QColor("#eff6ff")));
                } else if (log.action.contains("出库")) {
                    item->setForeground(QBrush(QColor("#16a34a")));
                    item->setBackground(QBrush(QColor("#f0fdf4")));
                }
            }

            m_recentLogTable->setItem(row, col, item);
        }
        m_recentLogTable->setRowHeight(row, 42);
    }
}

bool DashboardWidget::eventFilter(QObject* watched, QEvent* event)
{
    if ((watched == m_lowStockCountLabel || watched == m_lowStockCard || watched == m_riskPanel) &&
        event->type() == QEvent::MouseButtonPress) {
        emit lowStockClicked();
        return true;
    }

    return QWidget::eventFilter(watched, event);
}
