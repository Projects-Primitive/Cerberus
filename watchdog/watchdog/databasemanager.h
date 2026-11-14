#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include "device.h"

class DatabaseManager
{
public:
    DatabaseManager();

    bool open(const QString &path);
    bool createTables();
        bool saveDevice(const Device &device);
    bool addAlert(const QString &type, const QString &message, const QString &severity);
    int alertCount();

private:
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H