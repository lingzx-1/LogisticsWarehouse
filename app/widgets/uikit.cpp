#include "uikit.h"

#include <QBrush>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVariant>
#include <QVBoxLayout>

namespace {

constexpr int HiddenValueRole = Qt::UserRole;
constexpr int EmptyRowRole = Qt::UserRole + 11;

} // namespace

namespace UiKit {

QTableWidgetItem* createTableItem(const QString& text, Qt::Alignment alignment)
{
    auto* item = new QTableWidgetItem(text);
    item->setToolTip(text);
    item->setTextAlignment(alignment);
    return item;
}

QTableWidgetItem* createHiddenTableItem(const QString& value, Qt::Alignment alignment)
{
    auto* item = createTableItem(QString(), alignment);
    item->setData(HiddenValueRole, value);
    item->setToolTip(value);
    return item;
}

QString tableItemValue(const QTableWidgetItem* item)
{
    if (!item) {
        return QString();
    }

    const QVariant storedValue = item->data(HiddenValueRole);
    return storedValue.isValid() ? storedValue.toString() : item->text();
}

bool isEmptyRowItem(const QTableWidgetItem* item)
{
    return item && item->data(EmptyRowRole).toBool();
}

void showEmptyRow(QTableWidget* table, const QString& message)
{
    if (!table) {
        return;
    }

    table->clearSpans();
    table->setRowCount(1);
    auto* item = createTableItem(message, Qt::AlignCenter);
    item->setData(EmptyRowRole, true);
    item->setFlags(Qt::ItemIsEnabled);
    item->setForeground(QBrush(QColor("#94a3b8")));
    table->setItem(0, 0, item);
    if (table->columnCount() > 1) {
        table->setSpan(0, 0, 1, table->columnCount());
    }
    table->setRowHeight(0, 92);
}

QWidget* createBadge(const QString& text,
                     const QColor& textColor,
                     const QColor& backgroundColor,
                     const QColor& borderColor,
                     QWidget* parent,
                     int minWidth,
                     int height,
                     const QString& tooltip)
{
    auto* wrapper = new QWidget(parent);
    wrapper->setStyleSheet("background: transparent;");
    wrapper->setToolTip(tooltip.isEmpty() ? text : tooltip);

    auto* badge = new QLabel(text, wrapper);
    badge->setAlignment(Qt::AlignCenter);
    badge->setMinimumWidth(minWidth);
    badge->setFixedHeight(height);
    badge->setToolTip(tooltip.isEmpty() ? text : tooltip);
    badge->setStyleSheet(QString(
        "QLabel {"
        "  color: %1;"
        "  background: %2;"
        "  border: 1px solid %3;"
        "  border-radius: %4px;"
        "  font-weight: 800;"
        "  padding: 0 8px;"
        "}"
        ).arg(textColor.name(), backgroundColor.name(), borderColor.name())
         .arg(height / 2));

    auto* layout = new QHBoxLayout(wrapper);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->addWidget(badge, 0, Qt::AlignCenter);
    return wrapper;
}

QWidget* createPageHeader(const QString& title, const QString& subtitle, QWidget* parent)
{
    auto* wrapper = new QWidget(parent);
    wrapper->setStyleSheet(
        "QLabel#pageTitle { color: #0f172a; font-size: 20px; font-weight: 900; }"
        "QLabel#pageSubtitle { color: #64748b; font-size: 13px; }"
        );

    auto* titleLabel = new QLabel(title, wrapper);
    titleLabel->setObjectName("pageTitle");
    auto* subtitleLabel = new QLabel(subtitle, wrapper);
    subtitleLabel->setObjectName("pageSubtitle");

    auto* layout = new QVBoxLayout(wrapper);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(titleLabel);
    layout->addWidget(subtitleLabel);
    return wrapper;
}

void polishDialog(QWidget* dialog)
{
    if (!dialog) {
        return;
    }

    dialog->setStyleSheet(
        "QDialog { background: #f8fafc; }"
        "QLineEdit, QComboBox, QSpinBox {"
        "  min-height: 34px;"
        "  padding: 4px 10px;"
        "  border: 1px solid #cbd5e1;"
        "  border-radius: 8px;"
        "  background: #ffffff;"
        "  color: #1e293b;"
        "}"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: #2563eb; }"
        "QLabel { color: #334155; }"
        "QDialogButtonBox { button-layout: 0; }"
        "QPushButton {"
        "  min-height: 34px;"
        "  padding: 4px 14px;"
        "  border-radius: 8px;"
        "  font-weight: 700;"
        "  color: #475569;"
        "  background: #ffffff;"
        "  border: 1px solid #cbd5e1;"
        "}"
        "QPushButton:hover { background: #eff6ff; border-color: #93c5fd; color: #2563eb; }"
        "QPushButton:pressed { background: #dbeafe; border-color: #60a5fa; padding-top: 5px; }"
        );
}

} // namespace UiKit
