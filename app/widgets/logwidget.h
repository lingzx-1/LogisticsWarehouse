#ifndef LOGWIDGET_H
#define LOGWIDGET_H

#include <QWidget>

class QTableWidget;
class QPushButton;
class QLineEdit;
class QComboBox;

class LogWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LogWidget(QWidget *parent = nullptr);
    void refreshData();

private:
    void setupUi();
    void loadLogs();
    void applyFilters();
    void exportCsv();

    QTableWidget* m_table;
    QPushButton* m_refreshButton;
    QLineEdit* m_searchEdit;
    QComboBox* m_actionCombo;
    QComboBox* m_dateCombo;
    QPushButton* m_exportButton;
};

#endif // LOGWIDGET_H
