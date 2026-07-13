#ifndef LOGDAO_H
#define LOGDAO_H

#include <QString>
#include <QVector>

struct LogItem
{
    int id;
    QString productName;
    QString action;
    int quantity;
    QString location;
    int beforeQuantity = 0;
    int afterQuantity = 0;
    QString operatorName;
    QString createdAt;
};

class LogDAO
{
public:
    QVector<LogItem> findAll();
    QVector<LogItem> search(const QString& keyword,
                            const QString& action,
                            const QString& dateRange);

    bool addLogByProductName(const QString& productName,
                             const QString& action,
                             int quantity,
                             const QString& location,
                             QString* errorMessage = nullptr);

    bool ensureSchema(QString* errorMessage = nullptr);
};

#endif // LOGDAO_H
