#ifndef ORDERDAO_H
#define ORDERDAO_H

#include <QList>
#include <QString>

struct OrderRecord
{
    int id = 0;
    QString orderNo;
    int productId = 0;
    QString productName;
    QString sku;
    QString orderType;
    int quantity = 0;
    QString status;
    QString trackingNo;
    QString recipient;
    QString address;
    QString createdAt;
};

class OrderDAO
{
public:
    QList<OrderRecord> findAll(QString* errorMessage = nullptr);
    QList<OrderRecord> search(const QString& keyword,
                              const QString& status,
                              QString* errorMessage = nullptr);
    bool insert(const OrderRecord& order, QString* errorMessage = nullptr);
    bool updateLogistics(int id,
                         const QString& status,
                         const QString& trackingNo,
                         QString* errorMessage = nullptr);
};

#endif // ORDERDAO_H
