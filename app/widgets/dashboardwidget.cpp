#include "dashboardwidget.h"
#include "../database/dashboarddao.h"

#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QFont>

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void DashboardWidget::setupUi()
{
    auto* titleLabel = new QLabel("仓储系统首页概览", this);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    m_refreshButton = new QPushButton("刷新统计", this);

    auto* topLayout = new QHBoxLayout;
    topLayout->addWidget(titleLabel);
    topLayout->addStretch();
    topLayout->addWidget(m_refreshButton);

    m_productCountLabel = createValueLabel();
    m_totalInventoryLabel = createValueLabel();
    m_lowStockCountLabel = createValueLabel();
    m_todayLogCountLabel = createValueLabel();

    auto* gridLayout = new QGridLayout;
    gridLayout->setSpacing(16);

    auto* productCard = new QFrame(this);
    productCard->setFrameShape(QFrame::StyledPanel);
    auto* productLayout = new QVBoxLayout(productCard);
    productLayout->addWidget(createTitleLabel("商品总数"));
    productLayout->addWidget(m_productCountLabel);

    auto* inventoryCard = new QFrame(this);
    inventoryCard->setFrameShape(QFrame::StyledPanel);
    auto* inventoryLayout = new QVBoxLayout(inventoryCard);
    inventoryLayout->addWidget(createTitleLabel("库存总数"));
    inventoryLayout->addWidget(m_totalInventoryLabel);

    auto* lowStockCard = new QFrame(this);
    lowStockCard->setFrameShape(QFrame::StyledPanel);
    auto* lowStockLayout = new QVBoxLayout(lowStockCard);
    lowStockLayout->addWidget(createTitleLabel("低库存商品"));
    lowStockLayout->addWidget(m_lowStockCountLabel);

    auto* logCard = new QFrame(this);
    logCard->setFrameShape(QFrame::StyledPanel);
    auto* logLayout = new QVBoxLayout(logCard);
    logLayout->addWidget(createTitleLabel("今日操作次数"));
    logLayout->addWidget(m_todayLogCountLabel);

    gridLayout->addWidget(productCard, 0, 0);
    gridLayout->addWidget(inventoryCard, 0, 1);
    gridLayout->addWidget(lowStockCard, 1, 0);
    gridLayout->addWidget(logCard, 1, 1);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(topLayout);
    mainLayout->addLayout(gridLayout);
    mainLayout->addStretch();

    setLayout(mainLayout);

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        refreshData();
    });
}

QLabel* DashboardWidget::createTitleLabel(const QString& text)
{
    auto* label = new QLabel(text, this);
    QFont font = label->font();
    font.setPointSize(12);
    font.setBold(true);
    label->setFont(font);
    return label;
}

QLabel* DashboardWidget::createValueLabel()
{
    auto* label = new QLabel("0", this);
    QFont font = label->font();
    font.setPointSize(26);
    font.setBold(true);
    label->setFont(font);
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
}
