#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QString>
#include <QSqlDatabase>
#include "device.h"
#include "alert.h"
#include <QList>

class DatabaseManager
{
public:
    DatabaseManager();

    bool open(const QString &path);
    bool createTables();

    bool saveDevice(const Device &device);

    bool addAlert(const QString &type, const QString &message, const QString &severity);
    int alertCount();

    bool addVendor(const QString &prefix, const QString &vendorName);
    QString findVendor(const QString &prefix);
        QList<Device> allDevices();
            bool setDeviceStatus(const QString &mac, const QString &status);
                bool setDeviceName(const QString &mac, const QString &name);
            QList<Alert> allAlerts();
            bool acknowledgeAlert(int id);

private:
    QSqlDatabase m_db;
};

#endif // DATABASEMANAGER_H