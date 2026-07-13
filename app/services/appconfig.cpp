#include "appconfig.h"

#include <QCoreApplication>
#include <QFile>
#include <QSettings>

QString AppConfig::configPath()
{
    return QCoreApplication::applicationDirPath() + "/config.ini";
}

void AppConfig::ensureDefaultConfig()
{
    if (QFile::exists(configPath())) {
        return;
    }

    QSettings settings(configPath(), QSettings::IniFormat);
    settings.beginGroup("database");
    settings.setValue("host", "127.0.0.1");
    settings.setValue("port", 3306);
    settings.setValue("name", "warehouse_db");
    settings.setValue("user", "root");
    settings.setValue("password", "888");
    settings.endGroup();
    settings.sync();
}

DatabaseConfig AppConfig::database()
{
    ensureDefaultConfig();

    QSettings settings(configPath(), QSettings::IniFormat);
    DatabaseConfig config;
    settings.beginGroup("database");
    config.host = settings.value("host", config.host).toString();
    config.port = settings.value("port", config.port).toInt();
    config.databaseName = settings.value("name", config.databaseName).toString();
    config.user = settings.value("user", config.user).toString();
    config.password = settings.value("password", config.password).toString();
    settings.endGroup();
    return config;
}
