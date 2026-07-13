#ifndef TRACKINGDAO_H
#define TRACKINGDAO_H

#include <QJsonObject>
#include <QString>
#include <QVector>

struct TrackingLogEntry
{
    int id = 0;
    QString trackingNo;
    QString status;
    QString carrier;
    QString estimatedDelivery;
    QString createdAt;
    QJsonObject response;
};

class TrackingDAO
{
public:
    bool saveTrackingResponse(const QString& trackingNo,
                              const QJsonObject& response,
                              QString* errorMessage = nullptr);
    QJsonObject latestTrackingResponse(const QString& trackingNo,
                                       QString* errorMessage = nullptr);
    QVector<TrackingLogEntry> history(const QString& trackingNo,
                                      int limit = 10,
                                      QString* errorMessage = nullptr);

private:
    bool ensureTable(QString* errorMessage = nullptr);
};

#endif // TRACKINGDAO_H
