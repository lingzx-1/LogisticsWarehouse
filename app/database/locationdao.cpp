#include "locationdao.h"
#include "databasemanager.h"
#include "dberror.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

bool LocationDAO::ensureTable(QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS warehouse_locations ("
            "id INT PRIMARY KEY AUTO_INCREMENT,"
            "code VARCHAR(20) UNIQUE NOT NULL,"
            "area VARCHAR(20),"
            "shelf VARCHAR(20),"
            "level_no INT DEFAULT 1,"
            "capacity INT NOT NULL DEFAULT 100,"
            "status VARCHAR(20) DEFAULT '启用',"
            "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
            ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci"
            )) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    QSqlQuery seedQuery(DatabaseManager::instance().database());
    seedQuery.exec(
        "INSERT IGNORE INTO warehouse_locations (code, area, shelf, level_no, capacity, status) "
        "SELECT DISTINCT location, "
        "SUBSTRING_INDEX(location, '-', 1), "
        "SUBSTRING_INDEX(SUBSTRING_INDEX(location, '-', 2), '-', -1), "
        "CAST(SUBSTRING_INDEX(location, '-', -1) AS UNSIGNED), "
        "IFNULL(capacity, 100), '启用' "
        "FROM inventory"
        );

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QVector<LocationRecord> LocationDAO::findAll(QString* errorMessage)
{
    QVector<LocationRecord> locations;
    if (!ensureTable(errorMessage)) {
        return locations;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, code, area, shelf, level_no, capacity, status, created_at "
        "FROM warehouse_locations "
        "ORDER BY code"
        );

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return locations;
    }

    while (query.next()) {
        LocationRecord location;
        location.id = query.value(0).toInt();
        location.code = query.value(1).toString();
        location.area = query.value(2).toString();
        location.shelf = query.value(3).toString();
        location.level = query.value(4).toInt();
        location.capacity = query.value(5).toInt();
        location.status = query.value(6).toString();
        location.createdAt = query.value(7).toString();
        locations.append(location);
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return locations;
}

bool LocationDAO::insert(const LocationRecord& location, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO warehouse_locations (code, area, shelf, level_no, capacity, status) "
        "VALUES (:code, :area, :shelf, :level_no, :capacity, :status)"
        );
    query.bindValue(":code", location.code.trimmed());
    query.bindValue(":area", location.area.trimmed());
    query.bindValue(":shelf", location.shelf.trimmed());
    query.bindValue(":level_no", location.level);
    query.bindValue(":capacity", location.capacity);
    query.bindValue(":status", location.status.isEmpty() ? "启用" : location.status);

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

bool LocationDAO::update(const LocationRecord& location, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlDatabase db = DatabaseManager::instance().database();
    if (!db.transaction()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(db.lastError().text());
        }
        return false;
    }

    QString oldCode = location.code.trimmed();
    QSqlQuery oldCodeQuery(db);
    oldCodeQuery.prepare("SELECT code FROM warehouse_locations WHERE id = :id");
    oldCodeQuery.bindValue(":id", location.id);
    if (!oldCodeQuery.exec() || !oldCodeQuery.next()) {
        db.rollback();
        if (errorMessage) {
            *errorMessage = DbError::friendly(oldCodeQuery.lastError().text());
        }
        return false;
    }
    oldCode = oldCodeQuery.value(0).toString();

    QSqlQuery query(db);
    query.prepare(
        "UPDATE warehouse_locations SET code = :code, area = :area, shelf = :shelf, "
        "level_no = :level_no, capacity = :capacity, status = :status "
        "WHERE id = :id"
        );
    query.bindValue(":code", location.code.trimmed());
    query.bindValue(":area", location.area.trimmed());
    query.bindValue(":shelf", location.shelf.trimmed());
    query.bindValue(":level_no", location.level);
    query.bindValue(":capacity", location.capacity);
    query.bindValue(":status", location.status);
    query.bindValue(":id", location.id);

    if (!query.exec()) {
        db.rollback();
        if (errorMessage) {
            *errorMessage = DbError::friendly(query.lastError().text());
        }
        return false;
    }

    QSqlQuery syncQuery(db);
    syncQuery.prepare("UPDATE inventory SET location = :new_code, capacity = :capacity WHERE location = :old_code");
    syncQuery.bindValue(":new_code", location.code.trimmed());
    syncQuery.bindValue(":capacity", location.capacity);
    syncQuery.bindValue(":old_code", oldCode);
    if (!syncQuery.exec()) {
        db.rollback();
        if (errorMessage) {
            *errorMessage = DbError::friendly(syncQuery.lastError().text());
        }
        return false;
    }

    if (!db.commit()) {
        if (errorMessage) {
            *errorMessage = DbError::friendly(db.lastError().text());
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool LocationDAO::disable(int id, QString* errorMessage)
{
    if (!ensureTable(errorMessage)) {
        return false;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare("UPDATE warehouse_locations SET status = '停用' WHERE id = :id");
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
