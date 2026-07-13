#include "databasemanager.h"
#include "dberror.h"

#include <QSqlError>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

bool DatabaseManager::connect(const QString& host,
                              int port,
                              const QString& databaseName,
                              const QString& user,
                              const QString& password)
{
    if (QSqlDatabase::contains("warehouse_connection")) {
        m_db = QSqlDatabase::database("warehouse_connection");
    } else {
        m_db = QSqlDatabase::addDatabase("QMYSQL", "warehouse_connection");
    }

    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(databaseName);
    m_db.setUserName(user);
    m_db.setPassword(password);

    if (!m_db.open()) {
        m_lastError = DbError::friendly(m_db.lastError().text());
        return false;
    }

    m_lastError.clear();
    return true;
}

QSqlDatabase DatabaseManager::database() const
{
    return m_db;
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}
