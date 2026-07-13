#ifndef USERDAO_H
#define USERDAO_H

#include <QString>
#include <QVector>

struct UserRecord
{
    int id = 0;
    QString username;
    QString role;
    QString createdAt;
};

struct LoginLogRecord
{
    int id = 0;
    QString username;
    QString role;
    QString result;
    QString message;
    QString createdAt;
};

class UserDAO
{
public:
    bool ensureTable(QString* errorMessage = nullptr);
    bool login(const QString& username,
               const QString& password,
               UserRecord* user,
               QString* errorMessage = nullptr);
    QVector<UserRecord> findAll(QString* errorMessage = nullptr);
    bool insertUser(const QString& username,
                    const QString& password,
                    const QString& role,
                    QString* errorMessage = nullptr);
    bool updateRole(int id,
                    const QString& role,
                    QString* errorMessage = nullptr);
    bool resetPassword(int id,
                       const QString& password,
                       QString* errorMessage = nullptr);
    bool remove(int id,
                QString* errorMessage = nullptr);
    bool recordLogin(const QString& username,
                     const QString& role,
                     bool success,
                     const QString& message,
                     QString* errorMessage = nullptr);
    QVector<LoginLogRecord> loginHistory(int limit = 50,
                                         QString* errorMessage = nullptr);

private:
    QString passwordHash(const QString& password) const;
    bool seedDefaultUsers(QString* errorMessage = nullptr);
};

#endif // USERDAO_H
