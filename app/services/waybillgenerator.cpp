#include "waybillgenerator.h"

#include <QDateTime>
#include <QJsonArray>

QString WaybillGenerator::buildTrackingTimelineHtml(const QJsonObject& trackingResponse)
{
    const QJsonObject data = trackingResponse.value("data").toObject();
    const QJsonArray traces = data.value("traces").toArray();
    const QString status = data.value("status").toString("待处理");
    const QString estimatedDelivery = data.value("estimatedDelivery").toString("-");
    const QString carrier = data.value("carrier").toString("凌志星物流Mock");

    QString html;
    html += "<div style='font-family:Microsoft YaHei, Arial; color:#111827;'>";
    html += QString("<h2 style='margin:0 0 8px 0;'>物流轨迹</h2>"
                    "<div style='margin-bottom:10px; color:#374151;'>承运方：%1　当前状态：<b>%2</b>　预计到达：%3</div>")
                .arg(carrier.toHtmlEscaped(),
                     status.toHtmlEscaped(),
                     estimatedDelivery.toHtmlEscaped());

    if (traces.isEmpty()) {
        html += "<div style='padding:12px; border:1px dashed #9ca3af;'>暂无轨迹，请稍后同步物流状态。</div>";
    } else {
        html += "<table width='100%' cellspacing='0' cellpadding='8' style='border-collapse:collapse; font-size:14px;'>";
        for (int index = traces.size() - 1; index >= 0; --index) {
            const QJsonObject trace = traces.at(index).toObject();
            const bool latest = index == traces.size() - 1;
            const QString dotColor = latest ? "#2563eb" : "#9ca3af";
            html += QString(
                        "<tr>"
                        "<td style='width:34px; vertical-align:top; color:%1; font-size:24px;'>●</td>"
                        "<td style='border-bottom:1px solid #e5e7eb;'>"
                        "<div style='font-size:13px; color:#6b7280;'>%2　%3</div>"
                        "<div style='font-size:17px; font-weight:800; margin:3px 0;'>%4</div>"
                        "<div style='color:#374151;'>%5</div>"
                        "</td>"
                        "</tr>")
                        .arg(dotColor,
                             trace.value("time").toString().toHtmlEscaped(),
                             trace.value("location").toString().toHtmlEscaped(),
                             trace.value("status").toString().toHtmlEscaped(),
                             trace.value("remark").toString().toHtmlEscaped());
        }
        html += "</table>";
    }

    html += "</div>";
    return html;
}

QString WaybillGenerator::buildWaybillHtml(const OrderRecord& order, const QJsonObject& trackingResponse)
{
    const int seed = qAbs(order.trackingNo.right(6).toInt());
    const QString routeCode = QString("WH-%1-%2")
                                  .arg(seed % 90 + 10)
                                  .arg(seed % 900 + 100);
    const QString packageCode = QString("PKG-%1-%2")
                                    .arg(order.quantity, 3, 10, QChar('0'))
                                    .arg(order.id, 5, 10, QChar('0'));
    const QString serviceType = order.orderType == "入库订单" ? "供应商入库" : "仓配出库";
    const QString sender = order.orderType == "入库订单"
                               ? "供应商中心 / 华东供货仓"
                               : "凌志星智能仓 / A区发货台";
    const QString receiver = QString("%1 / %2").arg(order.recipient, order.address);
    const QString barcode = "|| ||| |||| | ||||| || |||| ||| || ||||| |||";

    return QString(
               "<div style='font-family:Microsoft YaHei, Arial; padding:16px; color:#111827;'>"
               "<div style='border:3px solid #111827; padding:14px;'>"
               "<table width='100%' cellspacing='0' cellpadding='0' style='border-collapse:collapse;'>"
               "<tr>"
               "<td style='font-size:30px; font-weight:800;'>凌志星物流</td>"
               "<td style='text-align:right; font-size:16px;'>电子面单<br><span style='font-size:26px; font-weight:800;'>%1</span></td>"
               "</tr>"
               "</table>"
               "<div style='margin:12px 0; text-align:center; font-family:Consolas; font-size:34px; letter-spacing:3px;'>%2</div>"
               "<div style='text-align:center; font-size:24px; font-weight:800; margin-bottom:12px;'>%3</div>"
               "<table width='100%' cellspacing='0' cellpadding='9' style='border-collapse:collapse; font-size:15px;'>"
               "<tr>"
               "<td style='border:1px solid #374151; width:22%; font-weight:bold;'>路由编码</td>"
               "<td style='border:1px solid #374151; font-size:22px; font-weight:800;'>%4</td>"
               "<td style='border:1px solid #374151; width:22%; font-weight:bold;'>服务类型</td>"
               "<td style='border:1px solid #374151;'>%5</td>"
               "</tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>订单号</td><td style='border:1px solid #374151;' colspan='3'>%6</td></tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>发件方</td><td style='border:1px solid #374151;' colspan='3'>%7</td></tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>收件方</td><td style='border:1px solid #374151;' colspan='3'>%8</td></tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>商品</td><td style='border:1px solid #374151;' colspan='3'>%9</td></tr>"
               "<tr>"
               "<td style='border:1px solid #374151; font-weight:bold;'>SKU</td><td style='border:1px solid #374151;'>%10</td>"
               "<td style='border:1px solid #374151; font-weight:bold;'>数量</td><td style='border:1px solid #374151; font-size:22px; font-weight:800;'>%11</td>"
               "</tr>"
               "<tr>"
               "<td style='border:1px solid #374151; font-weight:bold;'>订单类型</td><td style='border:1px solid #374151;'>%12</td>"
               "<td style='border:1px solid #374151; font-weight:bold;'>当前状态</td><td style='border:1px solid #374151;'>%13</td>"
               "</tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>包裹号</td><td style='border:1px solid #374151;' colspan='3'>%14</td></tr>"
               "<tr><td style='border:1px solid #374151; font-weight:bold;'>创建时间</td><td style='border:1px solid #374151;' colspan='3'>%15</td></tr>"
               "</table>"
               "<div style='margin-top:14px; border:1px dashed #6b7280; padding:10px; font-size:14px;'>"
               "<b>仓库处理备注：</b>扫描物流单号后进入订单处理流程，系统会同步库存、操作日志、首页统计、报表和仓库热力图。"
               "</div>"
               "<div style='margin-top:14px;'>%17</div>"
               "<table width='100%' cellspacing='0' cellpadding='8' style='margin-top:14px; border-collapse:collapse; font-size:13px;'>"
               "<tr>"
               "<td style='border:1px solid #9ca3af;'>揽收签名：</td>"
               "<td style='border:1px solid #9ca3af;'>仓库复核：</td>"
               "<td style='border:1px solid #9ca3af;'>打印时间：%16</td>"
               "</tr>"
               "</table>"
               "</div>"
               "</div>")
        .arg(order.trackingNo.toHtmlEscaped(),
             barcode,
             order.trackingNo.toHtmlEscaped(),
             routeCode,
             serviceType,
             order.orderNo.toHtmlEscaped(),
             sender.toHtmlEscaped(),
             receiver.toHtmlEscaped(),
             order.productName.toHtmlEscaped(),
             order.sku.toHtmlEscaped(),
             QString::number(order.quantity),
             order.orderType.toHtmlEscaped(),
             order.status.toHtmlEscaped(),
             packageCode,
             order.createdAt.toHtmlEscaped(),
             QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"),
             trackingResponse.isEmpty() ? QString() : buildTrackingTimelineHtml(trackingResponse));
}
