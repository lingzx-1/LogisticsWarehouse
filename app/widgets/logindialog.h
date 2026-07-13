#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include "../database/userdao.h"

#include <QDialog>

class QLabel;
class QEvent;
class QLineEdit;
class QMouseEvent;
class QPushButton;
class QShowEvent;
class QToolButton;
class QWidget;

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget* parent = nullptr);
    UserRecord currentUser() const;

private:
    void showEvent(QShowEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void setupUi();
    void positionClearButtons();
    void showError(const QString& message);
    void attemptLogin();
    void fillDemoAccount(const QString& username, const QString& password);

    QWidget* m_focusSink = nullptr;
    QLineEdit* m_usernameEdit;
    QLineEdit* m_passwordEdit;
    QToolButton* m_usernameClearButton = nullptr;
    QToolButton* m_passwordClearButton = nullptr;
    QLabel* m_errorLabel;
    QPushButton* m_loginButton;
    UserRecord m_currentUser;
};

#endif // LOGINDIALOG_H
