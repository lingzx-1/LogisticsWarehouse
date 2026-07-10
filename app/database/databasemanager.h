#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>

class DatabaseManager
{
public:
    static DatabaseManager& instance();

    bool connect(const QString& host,
                 int port,
                 const QString& databaseName,
                 const QString& user,
                 const QString& password);

    QSqlDatabase database() const;
    QString lastError() const;

private:
    DatabaseManager() = default;

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASEMANAGER_H
