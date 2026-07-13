#include "userdao.h"
#include "databasemanager.h"
#include "dberror.h"

#include <QCryptographicHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

bool UserDAO::ensureTable(QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    const QString createSql =
        "CREATE TABLE IF NOT EXISTS users ("
        "id INT PRIMARY KEY AUTO_INCREMENT,"
        "username VARCHAR(50) UNIQUE NOT NULL,"
        "password_hash CHAR(64) NOT NULL,"
        "role VARCHAR(30) NOT NULL,"
        "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci";

    if (!query.exec(createSql)) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (!seedDefaultUsers(errorMessage)) {
        return false;
    }

    QSqlQuery loginLogQuery(DatabaseManager::instance().database());
    if (!loginLogQuery.exec(
            "CREATE TABLE IF NOT EXISTS login_logs ("
            "id INT PRIMARY KEY AUTO_INCREMENT,"
            "username VARCHAR(50) NOT NULL,"
            "role VARCHAR(30),"
            "result VARCHAR(20) NOT NULL,"
            "message VARCHAR(255),"
            "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
            "INDEX idx_login_created_at (created_at)"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci"
            )) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(loginLogQuery.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool UserDAO::login(const QString& username,
                    const QString& password,
                    UserRecord* user,
                    QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, username, role, created_at "
        "FROM users "
        "WHERE username = :username AND password_hash = :password_hash"
        );
    query.bindValue(":username", username.trimmed());
    query.bindValue(":password_hash", passwordHash(password));

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (!query.next()) {
        if (errorMessage) {
            *errorMessage = "用户名或密码错误";
        }
        return false;
    }

    if (user) {
        user->id = query.value(0).toInt();
        user->username = query.value(1).toString();
        user->role = query.value(2).toString();
        user->createdAt = query.value(3).toString();
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QVector<UserRecord> UserDAO::findAll(QString* errorMessage)
{
    QVector<UserRecord> users;

    if (!ensureTable(errorMessage)) {
        return users;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, username, role, created_at "
        "FROM users "
        "ORDER BY id"
        );

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return users;
    }

    while (query.next()) {
        UserRecord user;
        user.id = query.value(0).toInt();
        user.username = query.value(1).toString();
        user.role = query.value(2).toString();
        user.createdAt = query.value(3).toString();
        users.append(user);
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return users;
}

bool UserDAO::insertUser(const QString& username,
                         const QString& password,
                         const QString& role,
                         QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    if (username.trimmed().isEmpty() || password.isEmpty() || role.trimmed().isEmpty()) {
        if (errorMessage) {
            *errorMessage = "用户名、密码和角色不能为空";
        }
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO users (username, password_hash, role) "
        "VALUES (:username, :password_hash, :role)"
        );
    query.bindValue(":username", username.trimmed());
    query.bindValue(":password_hash", passwordHash(password));
    query.bindValue(":role", role.trimmed());

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool UserDAO::updateRole(int id, const QString& role, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE users SET role = :role WHERE id = :id");
    query.bindValue(":role", role);
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool UserDAO::resetPassword(int id, const QString& password, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    if (password.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "新密码不能为空";
        }
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE users SET password_hash = :password_hash WHERE id = :id");
    query.bindValue(":password_hash", passwordHash(password));
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool UserDAO::remove(int id, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("DELETE FROM users WHERE id = :id AND username NOT IN ('admin', 'operator', 'viewer')");
    query.bindValue(":id", id);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (query.numRowsAffected() == 0) {
        if (errorMessage) {
            *errorMessage = "默认演示账号不能删除";
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool UserDAO::recordLogin(const QString& username,
                          const QString& role,
                          bool success,
                          const QString& message,
                          QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO login_logs (username, role, result, message) "
        "VALUES (:username, :role, :result, :message)"
        );
    query.bindValue(":username", username.trimmed().isEmpty() ? "unknown" : username.trimmed());
    query.bindValue(":role", role);
    query.bindValue(":result", success ? "成功" : "失败");
    query.bindValue(":message", message.left(255));

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QVector<LoginLogRecord> UserDAO::loginHistory(int limit, QString* errorMessage)
{
    QVector<LoginLogRecord> logs;

    if (!ensureTable(errorMessage)) {
        return logs;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, username, role, result, message, created_at "
        "FROM login_logs "
        "ORDER BY id DESC "
        "LIMIT :limit"
        );
    query.bindValue(":limit", limit);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return logs;
    }

    while (query.next()) {
        LoginLogRecord log;
        log.id = query.value(0).toInt();
        log.username = query.value(1).toString();
        log.role = query.value(2).toString();
        log.result = query.value(3).toString();
        log.message = query.value(4).toString();
        log.createdAt = query.value(5).toString();
        logs.append(log);
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return logs;
}

QString UserDAO::passwordHash(const QString& password) const
{
    const QByteArray data = password.toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

bool UserDAO::seedDefaultUsers(QString* errorMessage)
{
    QSqlQuery countQuery(DatabaseManager::instance().database());
    if (!countQuery.exec("SELECT COUNT(*) FROM users") || !countQuery.next()) {
        if (errorMessage) {
            *errorMessage = countQuery.lastError().text();
        }
        return false;
    }

    if (countQuery.value(0).toInt() > 0) {
        return true;
    }

    struct DefaultUser
    {
        const char* username;
        const char* password;
        const char* role;
    };

    const DefaultUser users[] = {
        {"admin", "admin123", "管理员"},
        {"operator", "operator123", "仓库操作员"},
        {"viewer", "viewer123", "查看人员"}
    };

    for (const DefaultUser& user : users) {
        QSqlQuery insertQuery(DatabaseManager::instance().database());
        insertQuery.prepare(
            "INSERT INTO users (username, password_hash, role) "
            "VALUES (:username, :password_hash, :role)"
            );
        insertQuery.bindValue(":username", user.username);
        insertQuery.bindValue(":password_hash", passwordHash(QString::fromUtf8(user.password)));
        insertQuery.bindValue(":role", QString::fromUtf8(user.role));

        if (!insertQuery.exec()) {
            if (errorMessage) {
                *errorMessage = insertQuery.lastError().text();
            }
            return false;
        }
    }

    return true;
}
