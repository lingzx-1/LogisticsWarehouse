#ifndef USERWIDGET_H
#define USERWIDGET_H

#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

class UserWidget : public QWidget
{
    Q_OBJECT

public:
    explicit UserWidget(QWidget* parent = nullptr);
    void setPermissionRole(const QString& role);

private:
    void setupUi();
    void refreshData();
    void addUser();
    void changeRole();
    void resetPassword();
    void removeUser();
    void showLoginHistory();
    int selectedUserId() const;

    QTableWidget* m_table;
    QPushButton* m_addButton;
    QPushButton* m_roleButton;
    QPushButton* m_passwordButton;
    QPushButton* m_removeButton;
    QPushButton* m_loginHistoryButton;
    QPushButton* m_refreshButton;
};

#endif // USERWIDGET_H
