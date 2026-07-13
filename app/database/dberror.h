#ifndef DBERROR_H
#define DBERROR_H

#include <QString>

class DbError
{
public:
    static QString friendly(const QString& rawError);
};

#endif // DBERROR_H
