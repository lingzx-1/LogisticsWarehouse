#include "orderwidget.h"
#include "uikit.h"
#include "../database/databasemanager.h"
#include "../database/inventorydao.h"
#include "../database/logdao.h"
#include "../database/productdao.h"
#include "../database/trackingdao.h"
#include "../services/logisticsapiservice.h"
#include "../services/waybillgenerator.h"

#include <QDateTime>
#include <QBrush>
#include <QColor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QFont>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrinter>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidgetItem>
#include <QTextEdit>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>
#include <QStringConverter>
#include <QVariant>

namespace {

QTableWidgetItem* createOrderItem(const QString& text, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QTableWidgetItem* createHiddenOrderItem(const QString& value, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignCenter)
{
    auto* item = createOrderItem(QString(), alignment);
    item->setData(Qt::UserRole, value);
    item->setToolTip(value);
    return item;
}

QString orderItemValue(const QTableWidgetItem* item)
{
    if (!item) {
        return QString();
    }

    const QVariant storedValue = item->data(Qt::UserRole);
    return storedValue.isValid() ? storedValue.toString() : item->text();
}

QWidget* createOrderBadge(const QString& text,
                          const QColor& textColor,
                          const QColor& backgroundColor,
                          const QColor& borderColor,
                          QWidget* parent,
                          const QString& tooltip = QString())
{
    auto* wrapper = new QWidget(parent);
    wrapper->setStyleSheet("background: transparent;");
    wrapper->setToolTip(tooltip.isEmpty() ? text : tooltip);

    auto* badge = new QLabel(text, wrapper);
    badge->setAlignment(Qt::AlignCenter);
    badge->setMinimumWidth(46);
    badge->setFixedHeight(22);
    badge->setToolTip(tooltip.isEmpty() ? text : tooltip);
    badge->setStyleSheet(QString(
        "QLabel {"
        "  color: %1;"
        "  background: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 11px;"
        "  font-weight: 700;"
        "  font-size: 12px;"
        "  padding: 0 6px;"
        "}"
        ).arg(textColor.name(), backgroundColor.name(), borderColor.name()));

    auto* layout = new QHBoxLayout(wrapper);
    layout->setContentsMargins(2, 0, 2, 0);
    layout->addWidget(badge, 0, Qt::AlignCenter);
    return wrapper;
}

QWidget* createOrderTypeBadge(const QString& type, QWidget* parent)
{
    if (type == "入库订单") {
        return createOrderBadge("入库", QColor("#15803d"), QColor("#dcfce7"), QColor("#bbf7d0"),
                                parent, "订单类型：入库订单\n用于供应商到仓、采购补货等入库流程");
    }

    if (type == "出库订单") {
        return createOrderBadge("出库", QColor("#c2410c"), QColor("#ffedd5"), QColor("#fed7aa"),
                                parent, "订单类型：出库订单\n用于客户发货、销售配送等出库流程");
    }

    return createOrderBadge(type, QColor("#475569"), QColor("#f1f5f9"), QColor("#cbd5e1"),
                            parent, "订单类型：" + type);
}

QWidget* createOrderStatusBadge(const QString& status, QWidget* parent)
{
    if (status == "待处理") {
        return createOrderBadge(status, QColor("#b45309"), QColor("#fef3c7"), QColor("#fde68a"),
                                parent, "物流状态：待处理\n订单尚未生成物流单或等待业务处理");
    }

    if (status == "已生成物流单") {
        return createOrderBadge("已生成", QColor("#1d4ed8"), QColor("#dbeafe"), QColor("#bfdbfe"),
                                parent, "物流状态：已生成物流单\n已获取模拟物流单号，可继续查询轨迹或预览面单");
    }

    if (status == "已揽收") {
        return createOrderBadge(status, QColor("#1d4ed8"), QColor("#dbeafe"), QColor("#bfdbfe"),
                                parent, "物流状态：已揽收\n承运方已接收该包裹");
    }

    if (status == "运输中") {
        return createOrderBadge(status, QColor("#0369a1"), QColor("#e0f2fe"), QColor("#bae6fd"),
                                parent, "物流状态：运输中\n包裹正在干线或区域运输");
    }

    if (status == "到达分拨中心") {
        return createOrderBadge("分拨中", QColor("#0369a1"), QColor("#e0f2fe"), QColor("#bae6fd"),
                                parent, "物流状态：到达分拨中心\n包裹已到达中转节点，等待分拨派送");
    }

    if (status == "派送中") {
        return createOrderBadge(status, QColor("#c2410c"), QColor("#ffedd5"), QColor("#fed7aa"),
                                parent, "物流状态：派送中\n包裹正在末端派送");
    }

    if (status == "已签收" || status == "已入库" || status == "已出库") {
        return createOrderBadge(status, QColor("#15803d"), QColor("#dcfce7"), QColor("#bbf7d0"),
                                parent, "物流状态：" + status + "\n该订单已完成对应流程");
    }

    return createOrderBadge(status, QColor("#475569"), QColor("#f1f5f9"), QColor("#cbd5e1"),
                            parent, "物流状态：" + status);
}

} // namespace

OrderWidget::OrderWidget(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    loadOrders();
}

void OrderWidget::refreshData()
{
    applyFilters();
}

void OrderWidget::setPermissionRole(const QString& role)
{
    const bool canOperate = role == "管理员" || role == "仓库操作员";
    const QString tip = "当前角色只能查询、预览和导出订单";

    m_addButton->setEnabled(canOperate);
    m_createTrackingButton->setEnabled(canOperate);
    m_queryStatusButton->setEnabled(canOperate);
    m_processButton->setEnabled(canOperate);

    m_addButton->setToolTip(canOperate ? QString() : tip);
    m_createTrackingButton->setToolTip(canOperate ? QString() : tip);
    m_queryStatusButton->setToolTip(canOperate ? QString() : tip);
    m_processButton->setToolTip(canOperate ? QString() : tip);
}

void OrderWidget::setupUi()
{
    setObjectName("orderRoot");
    setStyleSheet(
        "QWidget#orderRoot { background: #f8fafc; }"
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
        "QPushButton#primaryButton { color: #ffffff; background: #2563eb; border: 1px solid #2563eb; }"
        "QPushButton#primaryButton:hover { background: #1d4ed8; border-color: #1d4ed8; }"
        "QPushButton#primaryButton:pressed { background: #1e40af; border-color: #1e40af; padding-top: 6px; }"
        "QPushButton#secondaryButton { color: #475569; background: #ffffff; border: 1px solid #cbd5e1; }"
        "QPushButton#secondaryButton:hover { background: #f1f5f9; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton#secondaryButton:pressed { background: #e2e8f0; border-color: #60a5fa; padding-top: 6px; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; border-color: #e2e8f0; }"
        "QTableWidget#orderTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#orderTable::item { padding: 11px 12px; border: none; }"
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
        "QToolTip {"
        "  color: #1e293b;"
        "  background-color: #ffffff;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 6px;"
        "  padding: 6px 8px;"
        "}"
        );

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("搜索订单号、商品、SKU、物流单号、收件人或地址");

    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItems({
        "全部状态",
        "待处理",
        "已生成物流单",
        "已揽收",
        "运输中",
        "到达分拨中心",
        "派送中",
        "已签收",
        "已入库",
        "已出库"
    });

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItems({"全部类型", "入库订单", "出库订单"});

    m_addButton = new QPushButton("新增订单", this);
    m_createTrackingButton = new QPushButton("生成物流单", this);
    m_queryStatusButton = new QPushButton("查询物流", this);
    m_trackingHistoryButton = new QPushButton("轨迹历史", this);
    m_processButton = new QPushButton("处理订单", this);
    m_previewWaybillButton = new QPushButton("预览面单", this);
    m_refreshButton = new QPushButton("刷新", this);
    m_exportButton = new QPushButton("导出CSV", this);

    m_addButton->setObjectName("primaryButton");
    m_createTrackingButton->setObjectName("secondaryButton");
    m_queryStatusButton->setObjectName("secondaryButton");
    m_trackingHistoryButton->setObjectName("secondaryButton");
    m_processButton->setObjectName("secondaryButton");
    m_previewWaybillButton->setObjectName("secondaryButton");
    m_exportButton->setObjectName("secondaryButton");
    m_refreshButton->setObjectName("secondaryButton");

    m_searchEdit->setMinimumWidth(300);
    m_statusCombo->setMinimumWidth(160);
    m_typeCombo->setMinimumWidth(130);

    auto* filterLayout = new QHBoxLayout;
    filterLayout->setContentsMargins(0, 0, 0, 0);
    filterLayout->setSpacing(12);
    filterLayout->addWidget(m_searchEdit, 1);
    filterLayout->addWidget(m_statusCombo);
    filterLayout->addWidget(m_typeCombo);

    auto* actionLayout = new QHBoxLayout;
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(10);
    actionLayout->addStretch();
    actionLayout->addWidget(m_addButton);
    actionLayout->addWidget(m_createTrackingButton);
    actionLayout->addWidget(m_queryStatusButton);
    actionLayout->addWidget(m_trackingHistoryButton);
    actionLayout->addWidget(m_processButton);
    actionLayout->addWidget(m_previewWaybillButton);
    actionLayout->addWidget(m_exportButton);
    actionLayout->addWidget(m_refreshButton);

    auto* topLayout = new QVBoxLayout;
    topLayout->setContentsMargins(0, 0, 0, 4);
    topLayout->setSpacing(10);
    topLayout->addLayout(filterLayout);
    topLayout->addLayout(actionLayout);

    m_table = new QTableWidget(this);
    m_table->setObjectName("orderTable");
    m_table->setColumnCount(11);
    m_table->setHorizontalHeaderLabels({
        "ID", "订单号", "商品", "SKU", "类型", "数量", "状态", "物流单号", "收件人", "收件地址", "创建时间"
    });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setMinimumSectionSize(48);
    m_table->setColumnWidth(0, 56);
    m_table->setColumnWidth(1, 190);
    m_table->setColumnWidth(2, 170);
    m_table->setColumnWidth(3, 150);
    m_table->setColumnWidth(4, 84);
    m_table->setColumnWidth(5, 64);
    m_table->setColumnWidth(6, 96);
    m_table->setColumnWidth(7, 180);
    m_table->setColumnWidth(8, 110);
    m_table->setColumnWidth(9, 260);
    m_table->setColumnWidth(10, 170);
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
    mainLayout->addWidget(UiKit::createPageHeader("订单管理", "处理入库/出库订单、物流单号、轨迹查询和电子面单", this));
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_table);

    setLayout(mainLayout);

    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]() {
        applyFilters();
    });

    connect(m_statusCombo, &QComboBox::currentTextChanged, this, [this]() {
        applyFilters();
    });

    connect(m_typeCombo, &QComboBox::currentTextChanged, this, [this]() {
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

    connect(m_createTrackingButton, &QPushButton::clicked, this, [this]() {
        createTrackingNo();
    });

    connect(m_queryStatusButton, &QPushButton::clicked, this, [this]() {
        queryTrackingStatus();
    });

    connect(m_trackingHistoryButton, &QPushButton::clicked, this, [this]() {
        showTrackingHistory();
    });

    connect(m_processButton, &QPushButton::clicked, this, [this]() {
        processOrder();
    });

    connect(m_previewWaybillButton, &QPushButton::clicked, this, [this]() {
        previewWaybill();
    });

    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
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

void OrderWidget::loadOrders()
{
    OrderDAO dao;
    QString error;
    QList<OrderRecord> orders = dao.findAll(&error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "订单加载失败", error);
        return;
    }

    refreshTable(orders);
}

void OrderWidget::refreshTable(const QList<OrderRecord>& orders)
{
    m_hoveredRow = -1;
    m_table->clearSpans();
    m_table->setRowCount(orders.size());

    if (orders.isEmpty()) {
        UiKit::showEmptyRow(m_table, "暂无订单数据，或当前筛选条件没有匹配结果");
        return;
    }

    for (int row = 0; row < orders.size(); ++row) {
        const OrderRecord& order = orders.at(row);

        m_table->setItem(row, 0, createOrderItem(QString::number(order.id), Qt::AlignCenter));
        m_table->setItem(row, 1, createOrderItem(order.orderNo));
        m_table->setItem(row, 2, createOrderItem(order.productName));
        m_table->setItem(row, 3, createOrderItem(order.sku));
        m_table->setItem(row, 4, createHiddenOrderItem(order.orderType));
        m_table->setItem(row, 5, createOrderItem(QString::number(order.quantity), Qt::AlignCenter));
        m_table->setItem(row, 6, createHiddenOrderItem(order.status));
        m_table->setItem(row, 7, createOrderItem(order.trackingNo));
        m_table->setItem(row, 8, createOrderItem(order.recipient));
        m_table->setItem(row, 9, createOrderItem(order.address));
        m_table->setItem(row, 10, createOrderItem(order.createdAt, Qt::AlignCenter));
        m_table->setCellWidget(row, 4, createOrderTypeBadge(order.orderType, m_table));
        m_table->setCellWidget(row, 6, createOrderStatusBadge(order.status, m_table));

        refreshRowStyle(row, false);
        m_table->setRowHeight(row, 48);
    }

    for (int column : {1, 2, 3, 7}) {
        m_table->resizeColumnToContents(column);
    }

    m_table->setColumnWidth(1, qMax(m_table->columnWidth(1), 190));
    m_table->setColumnWidth(2, qMax(m_table->columnWidth(2), 170));
    m_table->setColumnWidth(3, qMax(m_table->columnWidth(3), 150));
    m_table->setColumnWidth(7, qMax(m_table->columnWidth(7), 180));
}

void OrderWidget::refreshRowStyle(int row, bool hovered)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }
    if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return;
    }

    const QString status = orderItemValue(m_table->item(row, 6));
    const bool completed = status == "已入库" || status == "已出库" || status == "已签收";
    const bool pending = status == "待处理";

    for (int col = 0; col < m_table->columnCount(); ++col) {
        QTableWidgetItem* item = m_table->item(row, col);
        if (!item) {
            continue;
        }

        QFont font = item->font();
        font.setBold(col == 1 || col == 5);
        item->setFont(font);

        if (hovered) {
            item->setBackground(QBrush(QColor("#eff6ff")));
            item->setForeground(QBrush(QColor("#1e293b")));
            continue;
        }

        if (pending) {
            item->setBackground(QBrush(QColor("#fffbeb")));
            item->setForeground(QBrush(col == 6 ? QColor("#b45309") : QColor("#1e293b")));
            continue;
        }

        if (completed) {
            item->setBackground(QBrush(QColor("#f8fafc")));
            item->setForeground(QBrush(QColor("#475569")));
            continue;
        }

        item->setBackground(QBrush());
        item->setForeground(QBrush(QColor("#1e293b")));
    }
}

void OrderWidget::applyFilters()
{
    OrderDAO dao;
    QString error;

    QString keyword = m_searchEdit->text().trimmed();
    QString status = m_statusCombo->currentText();
    QString orderType = m_typeCombo->currentText();

    if (status == "全部状态") {
        status.clear();
    }

    QList<OrderRecord> orders = dao.search(keyword, status, &error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "订单筛选失败", error);
        return;
    }

    if (orderType != "全部类型") {
        QList<OrderRecord> filtered;
        for (const OrderRecord& order : orders) {
            if (order.orderType == orderType) {
                filtered.append(order);
            }
        }
        orders = filtered;
    }

    refreshTable(orders);
}

bool OrderWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        refreshRowStyle(previousRow, false);
    }

    return QWidget::eventFilter(watched, event);
}

void OrderWidget::showAddDialog()
{
    ProductDAO productDao;
    QString productError;
    QList<ProductRecord> products = productDao.findAll(&productError);
    QList<ProductRecord> availableProducts;
    for (const ProductRecord& product : products) {
        if (product.status != "停用") {
            availableProducts.append(product);
        }
    }
    products = availableProducts;

    if (!productError.isEmpty()) {
        QMessageBox::warning(this, "商品加载失败", productError);
        return;
    }

    if (products.isEmpty()) {
        QMessageBox::warning(this, "新增失败", "请先添加商品");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("新增订单");

    auto* orderNoEdit = new QLineEdit(&dialog);
    orderNoEdit->setText("ORD" + QDateTime::currentDateTime().toString("yyyyMMddhhmmss")
                         + QString::number(QRandomGenerator::global()->bounded(100, 999)));

    auto* productCombo = new QComboBox(&dialog);
    for (const ProductRecord& product : products) {
        productCombo->addItem(product.name + " / " + product.sku, product.id);
    }

    auto* typeCombo = new QComboBox(&dialog);
    typeCombo->addItems({"入库订单", "出库订单"});

    auto* quantitySpin = new QSpinBox(&dialog);
    quantitySpin->setRange(1, 999999);
    quantitySpin->setValue(1);

    auto* recipientEdit = new QLineEdit(&dialog);
    recipientEdit->setText("凌志星智能仓收货组");

    auto* addressEdit = new QLineEdit(&dialog);
    addressEdit->setText("凌志星智能仓 / 收货月台");

    connect(typeCombo, &QComboBox::currentTextChanged, &dialog, [recipientEdit, addressEdit](const QString& type) {
        if (type == "入库订单") {
            recipientEdit->setText("凌志星智能仓收货组");
            addressEdit->setText("凌志星智能仓 / 收货月台");
        } else {
            recipientEdit->setText("张三");
            addressEdit->setText("上海市浦东新区模拟收货地址");
        }
    });

    auto* formLayout = new QFormLayout;
    formLayout->addRow("订单号", orderNoEdit);
    formLayout->addRow("商品", productCombo);
    formLayout->addRow("订单类型", typeCombo);
    formLayout->addRow("数量", quantitySpin);
    formLayout->addRow("收件人", recipientEdit);
    formLayout->addRow("收件地址", addressEdit);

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

    OrderRecord order;
    order.orderNo = orderNoEdit->text().trimmed();
    order.productId = productCombo->currentData().toInt();
    order.orderType = typeCombo->currentText();
    order.quantity = quantitySpin->value();
    order.status = "待处理";
    order.recipient = recipientEdit->text().trimmed();
    order.address = addressEdit->text().trimmed();

    if (order.orderNo.isEmpty()) {
        QMessageBox::warning(this, "新增失败", "订单号不能为空");
        return;
    }
    if (order.recipient.isEmpty() || order.address.isEmpty()) {
        QMessageBox::warning(this, "新增失败", "收件人和收件地址不能为空");
        return;
    }

    OrderDAO dao;
    QString error;
    if (!dao.insert(order, &error)) {
        QMessageBox::warning(this, "新增失败", error);
        return;
    }

    applyFilters();
    QMessageBox::information(this, "新增成功", "订单已新增");
}

OrderRecord OrderWidget::selectedOrder() const
{
    OrderRecord order;

    int row = m_table->currentRow();
    if (row < 0 || UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return order;
    }

    order.id = orderItemValue(m_table->item(row, 0)).toInt();
    order.orderNo = orderItemValue(m_table->item(row, 1));
    order.productName = orderItemValue(m_table->item(row, 2));
    order.sku = orderItemValue(m_table->item(row, 3));
    order.orderType = orderItemValue(m_table->item(row, 4));
    order.quantity = orderItemValue(m_table->item(row, 5)).toInt();
    order.status = orderItemValue(m_table->item(row, 6));
    order.trackingNo = orderItemValue(m_table->item(row, 7));
    order.recipient = orderItemValue(m_table->item(row, 8));
    order.address = orderItemValue(m_table->item(row, 9));
    order.createdAt = orderItemValue(m_table->item(row, 10));

    return order;
}

void OrderWidget::createTrackingNo()
{
    OrderRecord order = selectedOrder();

    if (order.id <= 0) {
        QMessageBox::warning(this, "生成失败", "请先选择一条订单");
        return;
    }

    if (order.status != "待处理" || !order.trackingNo.isEmpty()) {
        QMessageBox::warning(this, "生成失败", "只有待处理且未生成物流单的订单可以生成物流单");
        return;
    }

    QString error;
    if (!ensureTrackingNo(&order, &error)) {
        QMessageBox::warning(this, "生成失败", error);
        return;
    }

    applyFilters();
    QMessageBox::information(this, "生成成功", "物流单号：" + order.trackingNo);
}

void OrderWidget::queryTrackingStatus()
{
    OrderRecord order = selectedOrder();

    if (order.id <= 0) {
        QMessageBox::warning(this, "查询失败", "请先选择一条订单");
        return;
    }

    if (order.status == "已入库" || order.status == "已出库") {
        QMessageBox::warning(this, "查询失败", "该订单已经处理完成，不能继续更新物流状态");
        return;
    }

    QString ensureError;
    if (!ensureTrackingNo(&order, &ensureError)) {
        QMessageBox::warning(this, "查询失败", ensureError);
        return;
    }

    LogisticsApiService service;
    QString apiError;
    const QJsonObject trackingResponse = service.queryTracking(order.trackingNo, &apiError);
    if (!apiError.isEmpty()) {
        QMessageBox::warning(this, "查询失败", apiError);
        return;
    }

    const QString status = trackingResponse.value("data").toObject().value("status").toString("待处理");

    TrackingDAO trackingDao;
    QString trackingSaveError;
    trackingDao.saveTrackingResponse(order.trackingNo, trackingResponse, &trackingSaveError);

    OrderDAO dao;
    QString error;
    if (!dao.updateLogistics(order.id, status, order.trackingNo, &error)) {
        QMessageBox::warning(this, "查询失败", error);
        return;
    }

    applyFilters();
    order.status = status;
    showTrackingDialog(order, trackingResponse);
}

void OrderWidget::showTrackingHistory()
{
    const OrderRecord order = selectedOrder();

    if (order.id <= 0) {
        QMessageBox::warning(this, "查看失败", "请先选择一条订单");
        return;
    }

    if (order.trackingNo.isEmpty()) {
        QMessageBox::warning(this, "查看失败", "该订单还没有物流单号");
        return;
    }

    TrackingDAO dao;
    QString error;
    const QVector<TrackingLogEntry> entries = dao.history(order.trackingNo, 10, &error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "查看失败", error);
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("物流轨迹历史 - " + order.trackingNo);
    dialog.resize(760, 560);

    auto* table = new QTableWidget(&dialog);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"查询时间", "状态", "承运方", "预计到达", "轨迹节点数"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setRowCount(entries.size());

    for (int row = 0; row < entries.size(); ++row) {
        const TrackingLogEntry& entry = entries.at(row);
        const int traceCount = entry.response.value("data").toObject().value("traces").toArray().size();
        table->setItem(row, 0, new QTableWidgetItem(entry.createdAt));
        table->setItem(row, 1, new QTableWidgetItem(entry.status));
        table->setItem(row, 2, new QTableWidgetItem(entry.carrier));
        table->setItem(row, 3, new QTableWidgetItem(entry.estimatedDelivery));
        table->setItem(row, 4, new QTableWidgetItem(QString::number(traceCount)));
    }

    auto* detailEdit = new QTextEdit(&dialog);
    detailEdit->setReadOnly(true);
    detailEdit->setMinimumHeight(220);
    if (!entries.isEmpty()) {
        detailEdit->setHtml(WaybillGenerator::buildTrackingTimelineHtml(entries.first().response));
    } else {
        detailEdit->setHtml("<div style='font-family:Microsoft YaHei; padding:16px;'>暂无已保存的物流轨迹，请先点击“查询物流”。</div>");
    }

    connect(table, &QTableWidget::currentCellChanged, &dialog, [detailEdit, entries](int currentRow) {
        if (currentRow >= 0 && currentRow < entries.size()) {
            detailEdit->setHtml(WaybillGenerator::buildTrackingTimelineHtml(entries.at(currentRow).response));
        }
    });

    auto* closeButton = new QPushButton("关闭", &dialog);
    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addWidget(new QLabel(QString("物流单号：%1，最近保存 %2 条轨迹").arg(order.trackingNo).arg(entries.size()), &dialog));
    mainLayout->addWidget(table);
    mainLayout->addWidget(detailEdit);
    mainLayout->addLayout(buttonLayout);

    if (!entries.isEmpty()) {
        table->selectRow(0);
    }

    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

void OrderWidget::processOrder()
{
    OrderRecord order = selectedOrder();

    if (order.id <= 0) {
        QMessageBox::warning(this, "处理失败", "请先选择一条订单");
        return;
    }

    if (order.status == "已入库" || order.status == "已出库") {
        QMessageBox::warning(this, "处理失败", "该订单已经处理过");
        return;
    }

    if (order.trackingNo.isEmpty()) {
        QMessageBox::warning(this, "处理失败", "请先生成物流单，再处理订单");
        return;
    }

    bool ok = false;
    QString location = QInputDialog::getText(
        this,
        "处理订单",
        "请输入库位：",
        QLineEdit::Normal,
        "A-01-01",
        &ok
        );

    if (!ok) {
        return;
    }

    location = location.trimmed();
    if (location.isEmpty()) {
        QMessageBox::warning(this, "处理失败", "库位不能为空");
        return;
    }

    InventoryDAO inventoryDao;
    QString inventoryError;

    const bool inbound = order.orderType == "入库订单";
    bool inventoryOk = false;
    QSqlDatabase db = DatabaseManager::instance().database();

    if (!db.transaction()) {
        QMessageBox::warning(this, "处理失败", "事务开启失败：" + db.lastError().text());
        return;
    }

    if (inbound) {
        inventoryOk = inventoryDao.inboundByProductName(order.productName, location, order.quantity, &inventoryError);
    } else {
        inventoryOk = inventoryDao.outboundByProductName(order.productName, location, order.quantity, &inventoryError);
    }

    if (!inventoryOk) {
        db.rollback();
        QMessageBox::warning(this, "处理失败", inventoryError);
        return;
    }

    LogDAO logDao;
    QString logError;
    const QString action = inbound ? "订单入库" : "订单出库";

    if (!logDao.addLogByProductName(order.productName, action, order.quantity, location, &logError)) {
        db.rollback();
        QMessageBox::warning(this, "日志写入失败", logError);
        return;
    }

    OrderDAO orderDao;
    QString orderError;
    const QString status = inbound ? "已入库" : "已出库";

    if (!orderDao.updateLogistics(order.id, status, order.trackingNo, &orderError)) {
        db.rollback();
        QMessageBox::warning(this, "状态更新失败", orderError);
        return;
    }

    if (!db.commit()) {
        db.rollback();
        QMessageBox::warning(this, "处理失败", "事务提交失败：" + db.lastError().text());
        return;
    }

    emit inventoryChanged();
    applyFilters();

    QMessageBox::information(
        this,
        "处理成功",
        QString("%1 已完成，商品：%2，库位：%3，数量：%4")
            .arg(action, order.productName, location)
            .arg(order.quantity)
        );
}

bool OrderWidget::ensureTrackingNo(OrderRecord* order, QString* errorMessage)
{
    if (!order || order->id <= 0) {
        if (errorMessage) {
            *errorMessage = "请先选择一条订单";
        }
        return false;
    }

    if (!order->trackingNo.isEmpty()) {
        if (errorMessage) {
            errorMessage->clear();
        }
        return true;
    }

    if (order->status == "已入库" || order->status == "已出库") {
        if (errorMessage) {
            *errorMessage = "该订单已经处理完成，不能生成物流单";
        }
        return false;
    }

    QJsonObject request;
    request.insert("orderNo", order->orderNo);
    request.insert("productName", order->productName);
    request.insert("sku", order->sku);
    request.insert("quantity", order->quantity);
    request.insert("orderType", order->orderType);
    request.insert("recipient", order->recipient);
    request.insert("address", order->address);

    LogisticsApiService service;
    QString apiError;
    const QJsonObject response = service.createWaybill(request, &apiError);
    if (!apiError.isEmpty()) {
        if (errorMessage) {
            *errorMessage = apiError;
        }
        return false;
    }

    const QJsonObject data = response.value("data").toObject();
    const QString trackingNo = data.value("trackingNo").toString(data.value("waybillNo").toString());
    if (trackingNo.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "Mock API 未返回物流单号";
        }
        return false;
    }

    OrderDAO dao;
    QString daoError;
    if (!dao.updateLogistics(order->id, "已生成物流单", trackingNo, &daoError)) {
        if (errorMessage) {
            *errorMessage = daoError;
        }
        return false;
    }

    order->trackingNo = trackingNo;
    order->status = "已生成物流单";

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

void OrderWidget::showTrackingDialog(const OrderRecord& order, const QJsonObject& trackingResponse)
{
    QDialog dialog(this);
    dialog.setWindowTitle("物流轨迹查询 - " + order.trackingNo);
    dialog.resize(620, 560);

    auto* titleLabel = new QLabel(
        QString("订单：%1　物流单号：%2").arg(order.orderNo, order.trackingNo),
        &dialog
        );
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(13);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);

    auto* timelineEdit = new QTextEdit(&dialog);
    timelineEdit->setReadOnly(true);
    timelineEdit->setHtml(WaybillGenerator::buildTrackingTimelineHtml(trackingResponse));

    auto* responseEdit = new QTextEdit(&dialog);
    responseEdit->setReadOnly(true);
    responseEdit->setMaximumHeight(150);
    responseEdit->setPlainText(QString::fromUtf8(QJsonDocument(trackingResponse).toJson(QJsonDocument::Indented)));

    auto* closeButton = new QPushButton("关闭", &dialog);
    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(timelineEdit);
    mainLayout->addWidget(new QLabel("Mock API JSON 响应", &dialog));
    mainLayout->addWidget(responseEdit);
    mainLayout->addLayout(buttonLayout);

    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    dialog.exec();
}

void OrderWidget::previewWaybill()
{
    OrderRecord order = selectedOrder();

    if (order.id <= 0) {
        QMessageBox::warning(this, "预览失败", "请先选择一条订单");
        return;
    }

    QString trackingError;
    if (!ensureTrackingNo(&order, &trackingError)) {
        QMessageBox::warning(this, "预览失败", trackingError);
        return;
    }
    applyFilters();

    LogisticsApiService service;
    QString apiError;
    QJsonObject trackingResponse = service.queryTracking(order.trackingNo, &apiError);
    if (apiError.isEmpty()) {
        TrackingDAO trackingDao;
        QString trackingSaveError;
        trackingDao.saveTrackingResponse(order.trackingNo, trackingResponse, &trackingSaveError);

        const QString apiStatus = trackingResponse.value("data").toObject().value("status").toString();
        if (!apiStatus.isEmpty() && order.status != "已入库" && order.status != "已出库") {
            order.status = apiStatus;
        }
    } else {
        TrackingDAO trackingDao;
        QString trackingLoadError;
        trackingResponse = trackingDao.latestTrackingResponse(order.trackingNo, &trackingLoadError);
    }

    QDialog dialog(this);
    dialog.setWindowTitle("电子面单预览");
    dialog.resize(680, 820);

    auto* previewEdit = new QTextEdit(&dialog);
    previewEdit->setReadOnly(true);
    previewEdit->setHtml(WaybillGenerator::buildWaybillHtml(order, trackingResponse));

    auto* syncStatusButton = new QPushButton("同步物流状态", &dialog);
    auto* exportPdfButton = new QPushButton("导出PDF", &dialog);
    auto* printButton = new QPushButton("打印", &dialog);
    auto* closeButton = new QPushButton("关闭", &dialog);

    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(syncStatusButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(exportPdfButton);
    buttonLayout->addWidget(printButton);
    buttonLayout->addWidget(closeButton);

    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addWidget(previewEdit);
    mainLayout->addLayout(buttonLayout);

    connect(syncStatusButton, &QPushButton::clicked, &dialog, [this, previewEdit, &order]() {
        if (order.status == "已入库" || order.status == "已出库") {
            QMessageBox::information(this, "同步完成", "订单已完成处理，无需继续同步物流状态");
            return;
        }

        LogisticsApiService service;
        QString apiError;
        const QJsonObject trackingResponse = service.queryTracking(order.trackingNo, &apiError);
        if (!apiError.isEmpty()) {
            QMessageBox::warning(this, "同步失败", apiError);
            return;
        }

        const QString status = trackingResponse.value("data").toObject().value("status").toString("待处理");

        TrackingDAO trackingDao;
        QString trackingSaveError;
        trackingDao.saveTrackingResponse(order.trackingNo, trackingResponse, &trackingSaveError);

        OrderDAO dao;
        QString error;
        if (!dao.updateLogistics(order.id, status, order.trackingNo, &error)) {
            QMessageBox::warning(this, "同步失败", error);
            return;
        }

        order.status = status;
        previewEdit->setHtml(WaybillGenerator::buildWaybillHtml(order, trackingResponse));
        applyFilters();
        QMessageBox::information(this, "同步成功", "模拟物流状态：" + status);
    });

    connect(exportPdfButton, &QPushButton::clicked, &dialog, [previewEdit, &dialog, order]() {
        QString fileName = QFileDialog::getSaveFileName(
            &dialog,
            "导出电子面单PDF",
            order.trackingNo + ".pdf",
            "PDF Files (*.pdf)"
            );

        if (fileName.isEmpty()) {
            return;
        }

        if (!fileName.endsWith(".pdf", Qt::CaseInsensitive)) {
            fileName += ".pdf";
        }

        QPrinter printer(QPrinter::HighResolution);
        printer.setOutputFormat(QPrinter::PdfFormat);
        printer.setOutputFileName(fileName);
        previewEdit->print(&printer);
        QMessageBox::information(&dialog, "导出成功", "电子面单PDF已导出");
    });

    connect(printButton, &QPushButton::clicked, &dialog, [previewEdit, &dialog]() {
        QPrinter printer(QPrinter::HighResolution);
        QPrintDialog printDialog(&printer, &dialog);

        if (printDialog.exec() == QDialog::Accepted) {
            previewEdit->print(&printer);
        }
    });

    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);

    dialog.exec();
}

void OrderWidget::exportCsv()
{
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "导出订单",
        "orders.csv",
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
    out << QChar(0xFEFF);
    out << "ID,订单号,商品,SKU,类型,数量,状态,物流单号,收件人,收件地址,创建时间\n";

    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (UiKit::isEmptyRowItem(m_table->item(row, 0))) {
            continue;
        }
        QStringList values;

        for (int col = 0; col < m_table->columnCount(); ++col) {
            QTableWidgetItem* item = m_table->item(row, col);
            QString text = orderItemValue(item);
            text.replace("\"", "\"\"");
            values << "\"" + text + "\"";
        }

        out << values.join(",") << "\n";
    }

    file.close();
    QMessageBox::information(this, "导出成功", "订单数据已导出");
}
