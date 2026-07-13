#ifndef LOGISTICSAPISERVICE_H
#define LOGISTICSAPISERVICE_H

#include <QJsonObject>
#include <QString>

class LogisticsApiService
{
public:
    QString createTrackingNo(const QString& orderNo) const;
    QString queryTrackingStatus(const QString& trackingNo) const;
    QJsonObject createWaybill(const QJsonObject& request, QString* errorMessage = nullptr) const;
    QJsonObject queryTracking(const QString& trackingNo, QString* errorMessage = nullptr) const;

private:
    QJsonObject postJson(const QString& path,
                         const QJsonObject& request,
                         QString* errorMessage = nullptr) const;
};

#endif // LOGISTICSAPISERVICE_H
