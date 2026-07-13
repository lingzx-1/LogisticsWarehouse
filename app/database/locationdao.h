#ifndef LOCATIONDAO_H
#define LOCATIONDAO_H

#include <QString>
#include <QVector>

struct LocationRecord
{
    int id = 0;
    QString code;
    QString area;
    QString shelf;
    int level = 1;
    int capacity = 100;
    QString status = "启用";
    QString createdAt;
};

class LocationDAO
{
public:
    bool ensureTable(QString* errorMessage = nullptr);
    QVector<LocationRecord> findAll(QString* errorMessage = nullptr);
    bool insert(const LocationRecord& location, QString* errorMessage = nullptr);
    bool update(const LocationRecord& location, QString* errorMessage = nullptr);
    bool disable(int id, QString* errorMessage = nullptr);
};

#endif // LOCATIONDAO_H
