#ifndef LOCATIONWIDGET_H
#define LOCATIONWIDGET_H

#include "../database/locationdao.h"

#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

class QComboBox;
class QEvent;

class LocationWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LocationWidget(QWidget* parent = nullptr);
    void setPermissionRole(const QString& role);

signals:
    void locationsChanged();

private:
    void setupUi();
    void refreshData();
    void applyFilters();
    void refreshTable(const QVector<LocationRecord>& locations);
    void refreshAreaFilter(const QVector<LocationRecord>& locations);
    void refreshRowStyle(int row, bool hovered = false);
    void showAddDialog();
    void showEditDialog();
    void disableSelected();
    LocationRecord selectedLocation() const;

    QTableWidget* m_table;
    QComboBox* m_areaFilterCombo;
    QPushButton* m_addButton;
    QPushButton* m_editButton;
    QPushButton* m_disableButton;
    QPushButton* m_refreshButton;
    QVector<LocationRecord> m_locations;
    int m_hoveredRow = -1;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // LOCATIONWIDGET_H
