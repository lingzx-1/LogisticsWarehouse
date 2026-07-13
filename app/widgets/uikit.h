#ifndef UIKIT_H
#define UIKIT_H

#include <QColor>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QWidget>

namespace UiKit {

QTableWidgetItem* createTableItem(const QString& text,
                                  Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignLeft);
QTableWidgetItem* createHiddenTableItem(const QString& value,
                                        Qt::Alignment alignment = Qt::AlignVCenter | Qt::AlignCenter);
QString tableItemValue(const QTableWidgetItem* item);
bool isEmptyRowItem(const QTableWidgetItem* item);
void showEmptyRow(QTableWidget* table, const QString& message);
QWidget* createBadge(const QString& text,
                     const QColor& textColor,
                     const QColor& backgroundColor,
                     const QColor& borderColor,
                     QWidget* parent,
                     int minWidth = 58,
                     int height = 24,
                     const QString& tooltip = QString());
QWidget* createPageHeader(const QString& title, const QString& subtitle, QWidget* parent);
void polishDialog(QWidget* dialog);

} // namespace UiKit

#endif // UIKIT_H
