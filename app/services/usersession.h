#ifndef USERSESSION_H
#define USERSESSION_H

#include <QString>

class UserSession
{
public:
    static void setCurrentUser(const QString& username, const QString& role);
    static void clear();
    static QString username();
    static QString role();
    static bool isAdmin();
    static bool isOperator();
    static bool isViewer();
    static bool canOperateWarehouse();
    static bool canManageProducts();

private:
    static QString s_username;
    static QString s_role;
};

#endif // USERSESSION_H
