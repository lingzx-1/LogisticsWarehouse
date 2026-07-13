#ifndef INVENTORYDAO_H
#define INVENTORYDAO_H

#include <QList>
#include <QString>

struct InventoryItem
{
    int id = 0;
    int productId = 0;
    QString productName;
    QString sku;
    QString category;
    QString location;
    QString* errorMessage = nullptr;
    int quantity = 0;
    int safetyStock = 0;
    int capacity = 100;

    int utilizationPercent() const
    {
        return capacity > 0 ? quantity * 100 / capacity : 0;
    }
};

class InventoryDAO
{
public:
    QVector<InventoryItem> findAll();
    QVector<InventoryItem> search(const QString& keyword);

    bool inboundByProductName(const QString& productName,
                              const QString& location,
                              int quantity,
                              QString* errorMessage = nullptr);

    bool outboundByProductName(const QString& productName,
                               const QString& location,
                               int quantity,
                               QString* errorMessage = nullptr);

    bool ensureSchema(QString* errorMessage = nullptr);
};

#endif // INVENTORYDAO_H
