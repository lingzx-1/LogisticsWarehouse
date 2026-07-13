#ifndef WAYBILLGENERATOR_H
#define WAYBILLGENERATOR_H

#include "../database/orderdao.h"

#include <QJsonObject>
#include <QString>

class WaybillGenerator
{
public:
    static QString buildWaybillHtml(const OrderRecord& order,
                                    const QJsonObject& trackingResponse = QJsonObject());
    static QString buildTrackingTimelineHtml(const QJsonObject& trackingResponse);
};

#endif // WAYBILLGENERATOR_H
