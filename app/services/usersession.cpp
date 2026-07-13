#include "usersession.h"

QString UserSession::s_username = "system";
QString UserSession::s_role = "查看人员";

void UserSession::setCurrentUser(const QString& username, const QString& role)
{
    s_username = username.trimmed().isEmpty() ? "system" : username.trimmed();
    s_role = role.trimmed().isEmpty() ? "查看人员" : role.trimmed();
}

void UserSession::clear()
{
    s_username = "system";
    s_role = "查看人员";
}

QString UserSession::username()
{
    return s_username;
}

QString UserSession::role()
{
    return s_role;
}

bool UserSession::isAdmin()
{
    return s_role == "管理员";
}

bool UserSession::isOperator()
{
    return s_role == "仓库操作员";
}

bool UserSession::isViewer()
{
    return s_role == "查看人员";
}

bool UserSession::canOperateWarehouse()
{
    return isAdmin() || isOperator();
}

bool UserSession::canManageProducts()
{
    return isAdmin() || isOperator();
}
