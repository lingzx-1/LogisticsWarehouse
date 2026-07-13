#include "logisticsapiservice.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDateTime>
#include <QEventLoop>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

namespace {

class MockLogisticsApiServer
{
public:
    static MockLogisticsApiServer& instance()
    {
        static MockLogisticsApiServer server;
        return server;
    }

    quint16 port() const
    {
        return m_server.serverPort();
    }

private:
    MockLogisticsApiServer()
    {
        m_server.listen(QHostAddress::LocalHost, 0);

        QObject::connect(&m_server, &QTcpServer::newConnection, &m_server, [this]() {
            while (m_server.hasPendingConnections()) {
                QTcpSocket* socket = m_server.nextPendingConnection();
                QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket]() {
                    QByteArray buffer = socket->property("requestBuffer").toByteArray();
                    buffer += socket->readAll();
                    socket->setProperty("requestBuffer", buffer);

                    if (isCompleteHttpRequest(buffer)) {
                        handleRequest(socket, buffer);
                    }
                });
                QObject::connect(socket, &QTcpSocket::disconnected, socket, &QTcpSocket::deleteLater);
            }
        });
    }

    bool isCompleteHttpRequest(const QByteArray& request) const
    {
        const int headerEnd = request.indexOf("\r\n\r\n");
        if (headerEnd < 0) {
            return false;
        }

        int contentLength = 0;
        const QList<QByteArray> headerLines = request.left(headerEnd).split('\n');
        for (QByteArray line : headerLines) {
            line = line.trimmed();
            if (line.toLower().startsWith("content-length:")) {
                contentLength = line.mid(line.indexOf(':') + 1).trimmed().toInt();
                break;
            }
        }

        return request.size() >= headerEnd + 4 + contentLength;
    }

    void handleRequest(QTcpSocket* socket, const QByteArray& request)
    {
        const int lineEnd = request.indexOf("\r\n");
        const QByteArray requestLine = request.left(lineEnd);
        const QList<QByteArray> parts = requestLine.split(' ');
        const QString method = parts.size() > 0 ? QString::fromUtf8(parts.at(0)) : QString();
        const QString path = parts.size() > 1 ? QString::fromUtf8(parts.at(1)) : QString();
        const int headerEnd = request.indexOf("\r\n\r\n");
        const QByteArray body = headerEnd >= 0 ? request.mid(headerEnd + 4) : QByteArray();

        QJsonParseError parseError;
        const QJsonDocument bodyDoc = QJsonDocument::fromJson(body, &parseError);
        QJsonObject response;

        if (method != "POST") {
            response = errorResponse(405, "Mock API 仅支持 POST 请求");
        } else if (parseError.error != QJsonParseError::NoError || !bodyDoc.isObject()) {
            response = errorResponse(400, "请求体不是合法 JSON");
        } else if (path == "/api/logistics/waybill/create") {
            response = createWaybillResponse(bodyDoc.object());
        } else if (path == "/api/logistics/tracking/query") {
            response = trackingResponse(bodyDoc.object());
        } else {
            response = errorResponse(404, "接口不存在：" + path);
        }

        const QByteArray payload = QJsonDocument(response).toJson(QJsonDocument::Compact);
        QPointer<QTcpSocket> guardedSocket(socket);
        QTimer::singleShot(650, socket, [guardedSocket, payload]() {
            if (!guardedSocket) {
                return;
            }

            QByteArray http;
            http += "HTTP/1.1 200 OK\r\n";
            http += "Content-Type: application/json; charset=utf-8\r\n";
            http += "Content-Length: " + QByteArray::number(payload.size()) + "\r\n";
            http += "Connection: close\r\n\r\n";
            http += payload;

            guardedSocket->write(http);
            guardedSocket->disconnectFromHost();
        });
    }

    QJsonObject errorResponse(int code, const QString& message) const
    {
        return {
            {"code", code},
            {"message", message},
            {"data", QJsonObject()}
        };
    }

    QJsonObject createWaybillResponse(const QJsonObject& request) const
    {
        const QString orderNo = request.value("orderNo").toString();
        const QString suffix = QString::number(QRandomGenerator::global()->bounded(100000, 999999));
        const QString trackingNo = "LX"
                                   + QDateTime::currentDateTime().toString("yyyyMMddhhmmss")
                                   + suffix
                                   + orderNo.right(3);

        QJsonObject data;
        data.insert("waybillNo", trackingNo);
        data.insert("trackingNo", trackingNo);
        data.insert("status", "已生成物流单");
        data.insert("carrier", "凌志星物流Mock");
        data.insert("serviceType", request.value("orderType").toString() == "入库订单" ? "供应商入库" : "仓配出库");
        data.insert("orderNo", orderNo);
        data.insert("createdAt", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
        data.insert("estimatedDelivery", QDateTime::currentDateTime().addDays(2).toString("yyyy-MM-dd hh:mm:ss"));

        return {
            {"code", 200},
            {"message", "waybill created"},
            {"data", data}
        };
    }

    QJsonObject trackingResponse(const QJsonObject& request) const
    {
        const QString trackingNo = request.value("waybillNo").toString(request.value("trackingNo").toString());
        if (trackingNo.isEmpty()) {
            return errorResponse(400, "物流单号不能为空");
        }

        const QStringList statuses = {
            "已揽收",
            "运输中",
            "到达分拨中心",
            "派送中",
            "已签收"
        };
        const QStringList locations = {
            "凌志星智能仓",
            "华东分拨中心",
            "干线运输途中",
            "目的地配送站",
            "客户签收点"
        };
        const QStringList remarks = {
            "仓库已完成称重贴标，等待交接",
            "包裹已完成分拣，装车发往下一站",
            "车辆在途，预计按时到达",
            "快递员正在派送",
            "订单已签收，物流流程完成"
        };

        const int progress = QRandomGenerator::global()->bounded(statuses.size());
        const QDateTime now = QDateTime::currentDateTime();
        QJsonArray traces;

        for (int index = 0; index <= progress; ++index) {
            QJsonObject trace;
            trace.insert("time", now.addSecs(-3600 * (progress - index + 1)).toString("yyyy-MM-dd hh:mm:ss"));
            trace.insert("status", statuses.at(index));
            trace.insert("location", locations.at(index));
            trace.insert("remark", remarks.at(index));
            traces.append(trace);
        }

        QJsonObject data;
        data.insert("waybillNo", trackingNo);
        data.insert("trackingNo", trackingNo);
        data.insert("status", statuses.at(progress));
        data.insert("carrier", "凌志星物流Mock");
        data.insert("traces", traces);
        data.insert("estimatedDelivery", now.addSecs(3600 * (statuses.size() - progress + 8)).toString("yyyy-MM-dd hh:mm:ss"));

        return {
            {"code", 200},
            {"message", "tracking queried"},
            {"data", data}
        };
    }

    QTcpServer m_server;
};

QJsonObject responseData(const QJsonObject& response)
{
    return response.value("data").toObject();
}

}

QString LogisticsApiService::createTrackingNo(const QString& orderNo) const
{
    QJsonObject request;
    request.insert("orderNo", orderNo);

    QString error;
    const QJsonObject response = createWaybill(request, &error);
    const QString trackingNo = responseData(response).value("trackingNo").toString();

    if (!trackingNo.isEmpty()) {
        return trackingNo;
    }

    const QString suffix = QString::number(QRandomGenerator::global()->bounded(100000, 999999));
    return "LX" + QDateTime::currentDateTime().toString("yyyyMMddhhmmss") + suffix + orderNo.right(3);
}

QString LogisticsApiService::queryTrackingStatus(const QString& trackingNo) const
{
    QString error;
    const QJsonObject response = queryTracking(trackingNo, &error);
    const QString status = responseData(response).value("status").toString();
    return status.isEmpty() ? "待处理" : status;
}

QJsonObject LogisticsApiService::createWaybill(const QJsonObject& request, QString* errorMessage) const
{
    return postJson("/api/logistics/waybill/create", request, errorMessage);
}

QJsonObject LogisticsApiService::queryTracking(const QString& trackingNo, QString* errorMessage) const
{
    QJsonObject request;
    request.insert("waybillNo", trackingNo);
    request.insert("requestTime", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
    return postJson("/api/logistics/tracking/query", request, errorMessage);
}

QJsonObject LogisticsApiService::postJson(const QString& path,
                                          const QJsonObject& request,
                                          QString* errorMessage) const
{
    const MockLogisticsApiServer& server = MockLogisticsApiServer::instance();
    if (server.port() == 0) {
        if (errorMessage) {
            *errorMessage = "Mock API 服务启动失败";
        }
        return QJsonObject();
    }

    QNetworkAccessManager manager;
    QNetworkRequest networkRequest(QUrl(QString("http://127.0.0.1:%1%2").arg(server.port()).arg(path)));
    networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, "application/json; charset=utf-8");
    networkRequest.setRawHeader("X-Mock-Provider", "Lingzhixing-Logistics");

    QNetworkReply* reply = manager.post(networkRequest, QJsonDocument(request).toJson(QJsonDocument::Compact));
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);

    timeout.start(3000);
    loop.exec();

    if (!timeout.isActive()) {
        reply->abort();
        reply->deleteLater();
        if (errorMessage) {
            *errorMessage = "Mock API 请求超时";
        }
        return QJsonObject();
    }

    timeout.stop();

    if (reply->error() != QNetworkReply::NoError) {
        const QString error = reply->errorString();
        reply->deleteLater();
        if (errorMessage) {
            *errorMessage = error;
        }
        return QJsonObject();
    }

    const QByteArray payload = reply->readAll();
    reply->deleteLater();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) {
            *errorMessage = "Mock API 返回 JSON 解析失败";
        }
        return QJsonObject();
    }

    const QJsonObject response = doc.object();
    if (response.value("code").toInt() != 200) {
        if (errorMessage) {
            *errorMessage = response.value("message").toString("Mock API 返回失败");
        }
        return response;
    }

    if (errorMessage) {
        errorMessage->clear();
    }
    return response;
}
