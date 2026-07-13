#ifndef INVENTORYTASKWORKER_H
#define INVENTORYTASKWORKER_H

#include <QObject>
#include <QRunnable>
#include <QString>

class InventoryTaskWorker : public QObject, public QRunnable
{
    Q_OBJECT

public:
    InventoryTaskWorker(const QString& action,
                        const QString& productName,
                        const QString& location,
                        int quantity,
                        const QString& operatorName = "system");

signals:
    void taskFinished(bool success,
                      const QString& action,
                      const QString& productName,
                      const QString& location,
                      int quantity,
                      const QString& message);

protected:
    void run() override;

private:
    QString m_action;
    QString m_productName;
    QString m_location;
    int m_quantity;
    QString m_operatorName;
};

#endif // INVENTORYTASKWORKER_H
