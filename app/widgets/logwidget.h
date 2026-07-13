#ifndef LOGWIDGET_H
#define LOGWIDGET_H

#include "../database/logdao.h"

#include <QWidget>

class QTableWidget;
class QPushButton;
class QLineEdit;
class QComboBox;
class QEvent;

class LogWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LogWidget(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUi();
    void loadLogs();
    void refreshTable(const QVector<LogItem>& logs);
    void refreshOperators(const QVector<LogItem>& logs);
    void refreshRowStyle(int row, bool hovered = false);
    void applyFilters();
    void resetFilters();
    void showLogDetail(int row);
    void exportCsv();

    QTableWidget* m_table;
    QPushButton* m_refreshButton;
    QLineEdit* m_searchEdit;
    QComboBox* m_actionCombo;
    QComboBox* m_dateCombo;
    QComboBox* m_operatorCombo;
    QPushButton* m_resetButton;
    QPushButton* m_exportButton;
    int m_hoveredRow = -1;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};

#endif // LOGWIDGET_H
