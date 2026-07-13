#include "locationwidget.h"
#include "uikit.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QLabel>
#include <QMessageBox>
#include <QSpinBox>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QBrush>
#include <QSet>
#include <QTimer>
#include <QVariant>

namespace {

QTableWidgetItem* createLocationItem(const QString& text, Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QTableWidgetItem* createHiddenLocationItem(const QString& value,
                                           Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignCenter)
{
    auto* item = createLocationItem(QString(), alignment);
    item->setData(Qt::UserRole, value);
    item->setToolTip(value);
    return item;
}

QString locationItemValue(const QTableWidgetItem* item)
{
    if (!item) {
        return QString();
    }

    const QVariant storedValue = item->data(Qt::UserRole);
    return storedValue.isValid() ? storedValue.toString() : item->text();
}

QWidget* createLocationStatusBadge(const QString& status, QWidget* parent)
{
    auto* wrapper = new QWidget(parent);
    wrapper->setStyleSheet("background: transparent;");

    auto* badge = new QLabel(status, wrapper);
    badge->setAlignment(Qt::AlignCenter);
    badge->setMinimumWidth(58);
    badge->setFixedHeight(24);

    QString color = "#15803d";
    QString bg = "#dcfce7";
    QString border = "#bbf7d0";
    if (status == "停用") {
        color = "#64748b";
        bg = "#f1f5f9";
        border = "#cbd5e1";
    } else if (status == "空闲") {
        color = "#2563eb";
        bg = "#dbeafe";
        border = "#bfdbfe";
    }

    badge->setStyleSheet(QString(
        "QLabel {"
        "  color: %1;"
        "  background: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 12px;"
        "  font-weight: 700;"
        "}"
        ).arg(color, bg, border));

    auto* layout = new QHBoxLayout(wrapper);
    layout->setContentsMargins(8, 0, 8, 0);
    layout->addWidget(badge);
    layout->addStretch();
    return wrapper;
}

} // namespace

LocationWidget::LocationWidget(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
    refreshData();
}

void LocationWidget::setPermissionRole(const QString& role)
{
    const bool admin = role == "管理员";
    const bool operatorUser = role == "仓库操作员";
    const bool canEdit = admin || operatorUser;

    m_addButton->setEnabled(canEdit);
    m_editButton->setEnabled(canEdit);
    m_disableButton->setEnabled(admin);

    m_addButton->setToolTip(canEdit ? QString() : "当前角色只能查看库位");
    m_editButton->setToolTip(canEdit ? QString() : "当前角色只能查看库位");
    m_disableButton->setToolTip(admin ? QString() : "只有管理员可以停用库位");
}

void LocationWidget::setupUi()
{
    setObjectName("locationRoot");
    setStyleSheet(
        "QWidget#locationRoot { background: #f8fafc; }"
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
        "QPushButton#warningButton { color: #c2410c; background: #fff7ed; border: 1px solid #fed7aa; }"
        "QPushButton#warningButton:hover { background: #ffedd5; border-color: #fb923c; }"
        "QPushButton#warningButton:pressed { background: #fed7aa; border-color: #f97316; padding-top: 6px; }"
        "QPushButton:disabled { color: #94a3b8; background: #f1f5f9; border-color: #e2e8f0; }"
        "QTableWidget#locationTable {"
        "  border: 1px solid #e2e8f0;"
        "  border-radius: 10px;"
        "  background: #ffffff;"
        "  alternate-background-color: #f8fafc;"
        "  gridline-color: #eef2f7;"
        "  selection-background-color: #dbeafe;"
        "  selection-color: #1e293b;"
        "}"
        "QTableWidget#locationTable::item { padding: 11px 12px; border: none; }"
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
        );

    m_addButton = new QPushButton("新增库位", this);
    m_editButton = new QPushButton("编辑库位", this);
    m_disableButton = new QPushButton("停用库位", this);
    m_refreshButton = new QPushButton("刷新", this);
    m_addButton->setObjectName("primaryButton");
    m_editButton->setObjectName("secondaryButton");
    m_disableButton->setObjectName("warningButton");
    m_refreshButton->setObjectName("secondaryButton");

    m_areaFilterCombo = new QComboBox(this);
    m_areaFilterCombo->addItem("全部库区");
    m_areaFilterCombo->setMinimumWidth(150);

    auto* buttonLayout = new QHBoxLayout;
    buttonLayout->setContentsMargins(0, 0, 0, 4);
    buttonLayout->setSpacing(12);
    buttonLayout->addWidget(m_areaFilterCombo);
    buttonLayout->addSpacing(8);
    buttonLayout->addWidget(m_addButton);
    buttonLayout->addWidget(m_editButton);
    buttonLayout->addWidget(m_disableButton);
    buttonLayout->addWidget(m_refreshButton);
    buttonLayout->addStretch();

    m_table = new QTableWidget(this);
    m_table->setObjectName("locationTable");
    m_table->setColumnCount(8);
    m_table->setHorizontalHeaderLabels({"ID", "库位编码", "库区", "货架", "层号", "容量", "状态", "创建时间"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_table->horizontalHeader()->setHighlightSections(false);
    m_table->horizontalHeader()->setMinimumSectionSize(58);
    m_table->setColumnWidth(0, 64);
    m_table->setColumnWidth(1, 180);
    m_table->setColumnWidth(2, 90);
    m_table->setColumnWidth(3, 100);
    m_table->setColumnWidth(4, 90);
    m_table->setColumnWidth(5, 100);
    m_table->setColumnWidth(6, 110);
    m_table->setColumnWidth(7, 210);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setTextElideMode(Qt::ElideNone);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_table->setMouseTracking(true);
    m_table->viewport()->setMouseTracking(true);
    m_table->viewport()->installEventFilter(this);
    m_table->setMinimumHeight(420);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(48);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 20);
    mainLayout->setSpacing(14);
    mainLayout->addWidget(UiKit::createPageHeader("库位管理", "维护库区、货架、层号、容量和库位状态", this));
    mainLayout->addLayout(buttonLayout);
    mainLayout->addWidget(m_table);
    setLayout(mainLayout);

    connect(m_addButton, &QPushButton::clicked, this, [this]() { showAddDialog(); });
    connect(m_editButton, &QPushButton::clicked, this, [this]() { showEditDialog(); });
    connect(m_disableButton, &QPushButton::clicked, this, [this]() { disableSelected(); });
    connect(m_areaFilterCombo, &QComboBox::currentTextChanged, this, [this]() { applyFilters(); });
    connect(m_refreshButton, &QPushButton::clicked, this, [this]() {
        m_refreshButton->setText("刷新中...");
        m_refreshButton->setEnabled(false);
        refreshData();
        QTimer::singleShot(220, this, [this]() {
            m_refreshButton->setText("刷新");
            m_refreshButton->setEnabled(true);
        });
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
}

void LocationWidget::refreshData()
{
    LocationDAO dao;
    QString error;
    const QVector<LocationRecord> locations = dao.findAll(&error);

    if (!error.isEmpty()) {
        QMessageBox::warning(this, "库位加载失败", error);
        return;
    }

    m_locations = locations;
    refreshAreaFilter(m_locations);
    applyFilters();
}

void LocationWidget::applyFilters()
{
    QVector<LocationRecord> filtered;
    const QString area = m_areaFilterCombo ? m_areaFilterCombo->currentText() : "全部库区";

    for (const LocationRecord& location : m_locations) {
        if (area != "全部库区" && location.area != area) {
            continue;
        }
        filtered.append(location);
    }

    refreshTable(filtered);
}

void LocationWidget::refreshTable(const QVector<LocationRecord>& locations)
{
    m_hoveredRow = -1;
    m_table->clearSpans();
    m_table->setRowCount(locations.size());

    if (locations.isEmpty()) {
        UiKit::showEmptyRow(m_table, "暂无库位数据，或当前库区筛选没有匹配结果");
        return;
    }

    for (int row = 0; row < locations.size(); ++row) {
        const LocationRecord& location = locations.at(row);
        m_table->setItem(row, 0, createLocationItem(QString::number(location.id), Qt::AlignCenter));
        m_table->setItem(row, 1, createLocationItem(location.code));
        m_table->setItem(row, 2, createLocationItem(location.area, Qt::AlignCenter));
        m_table->setItem(row, 3, createLocationItem(location.shelf, Qt::AlignCenter));
        m_table->setItem(row, 4, createLocationItem(QString::number(location.level), Qt::AlignCenter));
        m_table->setItem(row, 5, createLocationItem(QString::number(location.capacity), Qt::AlignCenter));
        m_table->setItem(row, 6, createHiddenLocationItem(location.status));
        m_table->setCellWidget(row, 6, createLocationStatusBadge(location.status, m_table));
        m_table->setItem(row, 7, createLocationItem(location.createdAt));
        refreshRowStyle(row, false);
        m_table->setRowHeight(row, 48);
    }
}

void LocationWidget::refreshAreaFilter(const QVector<LocationRecord>& locations)
{
    if (!m_areaFilterCombo) {
        return;
    }

    const QString current = m_areaFilterCombo->currentText();
    QSet<QString> seen;
    QStringList areas;
    for (const LocationRecord& location : locations) {
        if (location.area.isEmpty() || seen.contains(location.area)) {
            continue;
        }
        seen.insert(location.area);
        areas << location.area;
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

void LocationWidget::refreshRowStyle(int row, bool hovered)
{
    if (!m_table || row < 0 || row >= m_table->rowCount()) {
        return;
    }

    const QString status = locationItemValue(m_table->item(row, 6));
    const bool disabled = status == "停用";
    const QColor background = hovered ? QColor("#eff6ff") : (disabled ? QColor("#f1f5f9") : QColor());
    const QColor foreground = disabled ? QColor("#94a3b8") : QColor("#1e293b");

    for (int col = 0; col < m_table->columnCount(); ++col) {
        QTableWidgetItem* item = m_table->item(row, col);
        if (!item) {
            continue;
        }
        item->setBackground(background.isValid() ? QBrush(background) : QBrush());
        item->setForeground(QBrush(hovered ? QColor("#1e293b") : foreground));
    }
}

void LocationWidget::showAddDialog()
{
    LocationRecord location;
    QDialog dialog(this);
    dialog.setWindowTitle("新增库位");
    UiKit::polishDialog(&dialog);

    auto* codeEdit = new QLineEdit(&dialog);
    auto* areaEdit = new QLineEdit(&dialog);
    auto* shelfEdit = new QLineEdit(&dialog);
    auto* levelSpin = new QSpinBox(&dialog);
    auto* capacitySpin = new QSpinBox(&dialog);
    auto* statusCombo = new QComboBox(&dialog);
    levelSpin->setRange(1, 99);
    capacitySpin->setRange(1, 999999);
    capacitySpin->setValue(100);
    statusCombo->addItems({"启用", "空闲", "停用"});

    auto* formLayout = new QFormLayout;
    formLayout->addRow("库位编码", codeEdit);
    formLayout->addRow("库区", areaEdit);
    formLayout->addRow("货架", shelfEdit);
    formLayout->addRow("层号", levelSpin);
    formLayout->addRow("容量", capacitySpin);
    formLayout->addRow("状态", statusCombo);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    location.code = codeEdit->text().trimmed();
    location.area = areaEdit->text().trimmed();
    location.shelf = shelfEdit->text().trimmed();
    location.level = levelSpin->value();
    location.capacity = capacitySpin->value();
    location.status = statusCombo->currentText();

    if (location.code.isEmpty()) {
        QMessageBox::warning(this, "新增失败", "库位编码不能为空");
        return;
    }

    LocationDAO dao;
    QString error;
    if (!dao.insert(location, &error)) {
        QMessageBox::warning(this, "新增失败", error);
        return;
    }

    refreshData();
    emit locationsChanged();
}

void LocationWidget::showEditDialog()
{
    LocationRecord location = selectedLocation();
    if (location.id <= 0) {
        QMessageBox::warning(this, "编辑失败", "请先选择一条库位记录");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("编辑库位");
    UiKit::polishDialog(&dialog);

    auto* codeEdit = new QLineEdit(location.code, &dialog);
    auto* areaEdit = new QLineEdit(location.area, &dialog);
    auto* shelfEdit = new QLineEdit(location.shelf, &dialog);
    auto* levelSpin = new QSpinBox(&dialog);
    auto* capacitySpin = new QSpinBox(&dialog);
    auto* statusCombo = new QComboBox(&dialog);
    levelSpin->setRange(1, 99);
    levelSpin->setValue(location.level);
    capacitySpin->setRange(1, 999999);
    capacitySpin->setValue(location.capacity);
    statusCombo->addItems({"启用", "空闲", "停用"});
    statusCombo->setCurrentText(location.status);

    auto* formLayout = new QFormLayout;
    formLayout->addRow("库位编码", codeEdit);
    formLayout->addRow("库区", areaEdit);
    formLayout->addRow("货架", shelfEdit);
    formLayout->addRow("层号", levelSpin);
    formLayout->addRow("容量", capacitySpin);
    formLayout->addRow("状态", statusCombo);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto* mainLayout = new QVBoxLayout(&dialog);
    mainLayout->addLayout(formLayout);
    mainLayout->addWidget(buttonBox);

    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    location.code = codeEdit->text().trimmed();
    location.area = areaEdit->text().trimmed();
    location.shelf = shelfEdit->text().trimmed();
    location.level = levelSpin->value();
    location.capacity = capacitySpin->value();
    location.status = statusCombo->currentText();

    LocationDAO dao;
    QString error;
    if (!dao.update(location, &error)) {
        QMessageBox::warning(this, "编辑失败", error);
        return;
    }

    refreshData();
    emit locationsChanged();
}

void LocationWidget::disableSelected()
{
    const LocationRecord location = selectedLocation();
    if (location.id <= 0) {
        QMessageBox::warning(this, "停用失败", "请先选择一条库位记录");
        return;
    }

    if (QMessageBox::question(this, "确认停用", "确定要停用该库位吗？") != QMessageBox::Yes) {
        return;
    }

    LocationDAO dao;
    QString error;
    if (!dao.disable(location.id, &error)) {
        QMessageBox::warning(this, "停用失败", error);
        return;
    }

    refreshData();
    emit locationsChanged();
}

bool LocationWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (m_table && watched == m_table->viewport() && event->type() == QEvent::Leave) {
        const int previousRow = m_hoveredRow;
        m_hoveredRow = -1;
        refreshRowStyle(previousRow, false);
    }

    return QWidget::eventFilter(watched, event);
}

LocationRecord LocationWidget::selectedLocation() const
{
    LocationRecord location;
    const int row = m_table->currentRow();
    if (row < 0 || UiKit::isEmptyRowItem(m_table->item(row, 0))) {
        return location;
    }

    location.id = m_table->item(row, 0)->text().toInt();
    location.code = m_table->item(row, 1)->text();
    location.area = m_table->item(row, 2)->text();
    location.shelf = m_table->item(row, 3)->text();
    location.level = m_table->item(row, 4)->text().toInt();
    location.capacity = m_table->item(row, 5)->text().toInt();
    location.status = locationItemValue(m_table->item(row, 6));
    location.createdAt = m_table->item(row, 7)->text();
    return location;
}
