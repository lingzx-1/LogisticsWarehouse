#include "trackingdao.h"
#include "databasemanager.h"

#include <QJsonDocument>
#include <QSqlError>
#include <QSqlQuery>

bool TrackingDAO::ensureTable(QString* errorMessage)
{
    QSqlQuery query(DatabaseManager::instance().database());
    const bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS tracking_logs ("
        "id INT PRIMARY KEY AUTO_INCREMENT,"
        "tracking_no VARCHAR(50) NOT NULL,"
        "status VARCHAR(30),"
        "carrier VARCHAR(80),"
        "estimated_delivery VARCHAR(30),"
        "payload_json LONGTEXT NOT NULL,"
        "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
        "INDEX idx_tracking_no (tracking_no)"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci"
        );

    if (!ok) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

bool TrackingDAO::saveTrackingResponse(const QString& trackingNo,
                                       const QJsonObject& response,
                                       QString* errorMessage)
{
    if (trackingNo.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "物流单号不能为空";
        }
        return false;
    }

    if (response.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "物流轨迹响应不能为空";
        }
        return false;
    }

    if (!ensureTable(errorMessage)) {
        return false;
    }

    const QJsonObject data = response.value("data").toObject();
    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "INSERT INTO tracking_logs "
        "(tracking_no, status, carrier, estimated_delivery, payload_json) "
        "VALUES (:tracking_no, :status, :carrier, :estimated_delivery, :payload_json)"
        );
    query.bindValue(":tracking_no", trackingNo);
    query.bindValue(":status", data.value("status").toString());
    query.bindValue(":carrier", data.value("carrier").toString());
    query.bindValue(":estimated_delivery", data.value("estimatedDelivery").toString());
    query.bindValue(":payload_json", QString::fromUtf8(QJsonDocument(response).toJson(QJsonDocument::Compact)));

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return false;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return true;
}

QJsonObject TrackingDAO::latestTrackingResponse(const QString& trackingNo,
                                                QString* errorMessage)
{
    if (trackingNo.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "物流单号不能为空";
        }
        return QJsonObject();
    }

    if (!ensureTable(errorMessage)) {
        return QJsonObject();
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT payload_json "
        "FROM tracking_logs "
        "WHERE tracking_no = :tracking_no "
        "ORDER BY id DESC "
        "LIMIT 1"
        );
    query.bindValue(":tracking_no", trackingNo);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return QJsonObject();
    }

    if (!query.next()) {
        if (errorMessage) {
            errorMessage->clear();
        }
        return QJsonObject();
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(query.value(0).toString().toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) {
            *errorMessage = "物流轨迹 JSON 解析失败";
        }
        return QJsonObject();
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return doc.object();
}

QVector<TrackingLogEntry> TrackingDAO::history(const QString& trackingNo,
                                               int limit,
                                               QString* errorMessage)
{
    QVector<TrackingLogEntry> entries;

    if (trackingNo.isEmpty()) {
        if (errorMessage) {
            *errorMessage = "物流单号不能为空";
        }
        return entries;
    }

    if (!ensureTable(errorMessage)) {
        return entries;
    }

    QSqlQuery query(DatabaseManager::instance().database());
    query.prepare(
        "SELECT id, tracking_no, status, carrier, estimated_delivery, payload_json, created_at "
        "FROM tracking_logs "
        "WHERE tracking_no = :tracking_no "
        "ORDER BY id DESC "
        "LIMIT :limit"
        );
    query.bindValue(":tracking_no", trackingNo);
    query.bindValue(":limit", limit);

    if (!query.exec()) {
        if (errorMessage) {
            *errorMessage = query.lastError().text();
        }
        return entries;
    }

    while (query.next()) {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(query.value(5).toString().toUtf8(), &parseError);

        TrackingLogEntry entry;
        entry.id = query.value(0).toInt();
        entry.trackingNo = query.value(1).toString();
        entry.status = query.value(2).toString();
        entry.carrier = query.value(3).toString();
        entry.estimatedDelivery = query.value(4).toString();
        entry.createdAt = query.value(6).toString();
        if (parseError.error == QJsonParseError::NoError && doc.isObject()) {
            entry.response = doc.object();
        }
        entries.append(entry);
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return entries;
}
