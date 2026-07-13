#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QString>

struct DatabaseConfig
{
    QString host = "127.0.0.1";
    int port = 3306;
    QString databaseName = "warehouse_db";
    QString user = "root";
    QString password = "888";
};

class AppConfig
{
public:
    static DatabaseConfig database();
    static QString configPath();
    static void ensureDefaultConfig();
};

#endif // APPCONFIG_H
