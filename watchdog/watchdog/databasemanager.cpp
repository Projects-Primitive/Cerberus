#include <QDateTime>
#include "databasemanager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

DatabaseManager::DatabaseManager()
{
}

bool DatabaseManager::open(const QString &path)
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path);

    if (!m_db.open()) {
        qDebug() << "Cannot open database:" << m_db.lastError().text();
        return false;
    }
    return true;
}

bool DatabaseManager::createTables()
{
    QSqlQuery query;

    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS devices ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "ip TEXT, mac TEXT UNIQUE, vendor TEXT, device_name TEXT, "
        "status TEXT, first_seen TEXT, last_seen TEXT, trusted INTEGER DEFAULT 0)");

    ok = ok && query.exec(
             "CREATE TABLE IF NOT EXISTS mac_vendors ("
             "prefix TEXT PRIMARY KEY, vendor_name TEXT)");

    ok = ok && query.exec(
             "CREATE TABLE IF NOT EXISTS alerts ("
             "id INTEGER PRIMARY KEY AUTOINCREMENT, "
             "type TEXT, message TEXT, severity TEXT, "
             "timestamp TEXT, acknowledged INTEGER DEFAULT 0)");

    ok = ok && query.exec(
             "CREATE TABLE IF NOT EXISTS settings ("
             "key TEXT PRIMARY KEY, value TEXT)");

    if (!ok)
        qDebug() << "Create tables failed:" << query.lastError().text();
    return ok;
}bool DatabaseManager::saveDevice(const Device &device)
{
    QString format = "yyyy-MM-dd HH:mm:ss";

    QSqlQuery check;
    check.prepare("SELECT id FROM devices WHERE mac = :mac");
    check.bindValue(":mac", device.mac());
    check.exec();

    if (check.next()) {
        QSqlQuery update;
        update.prepare("UPDATE devices SET ip = :ip, vendor = :vendor, "
                       "device_name = COALESCE(NULLIF(:name, 'Unknown'), device_name), "
                       "last_seen = :last WHERE mac = :mac");
        update.bindValue(":ip", device.ip());
        update.bindValue(":vendor", device.vendor());
        update.bindValue(":name", device.deviceName());
        update.bindValue(":last", device.lastSeen().toString(format));
        update.bindValue(":mac", device.mac());
        update.exec();
        return false;
    }

    QSqlQuery insert;
    insert.prepare("INSERT INTO devices "
                   "(ip, mac, vendor, device_name, status, first_seen, last_seen, trusted) "
                   "VALUES (:ip, :mac, :vendor, :name, :status, :first, :last, :trusted)");
    insert.bindValue(":ip", device.ip());
    insert.bindValue(":mac", device.mac());
    insert.bindValue(":vendor", device.vendor());
    insert.bindValue(":name", device.deviceName());
    insert.bindValue(":status", device.status());
    insert.bindValue(":first", device.firstSeen().toString(format));
    insert.bindValue(":last", device.lastSeen().toString(format));
    insert.bindValue(":trusted", device.status() == "Trusted" ? 1 : 0);
    insert.exec();
    return true;
}
bool DatabaseManager::addAlert(const QString &type, const QString &message, const QString &severity)
{
    QSqlQuery query;
    query.prepare("INSERT INTO alerts (type, message, severity, timestamp, acknowledged) "
                  "VALUES (:type, :message, :severity, :time, 0)");
    query.bindValue(":type", type);
    query.bindValue(":message", message);
    query.bindValue(":severity", severity);
    query.bindValue(":time", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    return query.exec();
}

int DatabaseManager::alertCount()
{
    QSqlQuery query("SELECT COUNT(*) FROM alerts");
    if (query.next())
        return query.value(0).toInt();
    return 0;
}
bool DatabaseManager::addVendor(const QString &prefix, const QString &vendorName)
{
    QSqlQuery query;
    query.prepare("INSERT OR REPLACE INTO mac_vendors (prefix, vendor_name) "
                  "VALUES (:prefix, :name)");
    query.bindValue(":prefix", prefix.toUpper());
    query.bindValue(":name", vendorName);
    return query.exec();
}

QString DatabaseManager::findVendor(const QString &prefix)
{
    QSqlQuery query;
    query.prepare("SELECT vendor_name FROM mac_vendors WHERE prefix = :prefix");
    query.bindValue(":prefix", prefix.toUpper());
    if (query.exec() && query.next())
        return query.value(0).toString();
    return "Unknown";
}
QList<Device> DatabaseManager::allDevices()
{
    QList<Device> list;
    QString format = "yyyy-MM-dd HH:mm:ss";

    QSqlQuery query("SELECT ip, mac, vendor, device_name, status, first_seen, last_seen "
                    "FROM devices ORDER BY last_seen DESC");
    while (query.next()) {
        Device d(query.value(0).toString(), query.value(1).toString());
        d.setVendor(query.value(2).toString());
        d.setDeviceName(query.value(3).toString());
        d.setStatus(query.value(4).toString());
        d.setFirstSeen(QDateTime::fromString(query.value(5).toString(), format));
        d.setLastSeen(QDateTime::fromString(query.value(6).toString(), format));
        list.append(d);
    }
    return list;
}
bool DatabaseManager::setDeviceStatus(const QString &mac, const QString &status)
{
    QSqlQuery query;
    query.prepare("UPDATE devices SET status = :status, trusted = :trusted WHERE mac = :mac");
    query.bindValue(":status", status);
    query.bindValue(":trusted", status == "Trusted" ? 1 : 0);
    query.bindValue(":mac", mac);
    return query.exec();
}
bool DatabaseManager::setDeviceName(const QString &mac, const QString &name)
{
    QSqlQuery query;
    query.prepare("UPDATE devices SET device_name = :name WHERE mac = :mac");
    query.bindValue(":name", name);
    query.bindValue(":mac", mac);
    return query.exec();
}
QList<Alert> DatabaseManager::allAlerts()
{
    QList<Alert> list;

    QSqlQuery query("SELECT id, type, message, severity, timestamp, acknowledged "
                    "FROM alerts ORDER BY timestamp DESC, id DESC");
    while (query.next()) {
        Alert a(query.value(1).toString(),
                query.value(2).toString(),
                query.value(3).toString());
        a.setId(query.value(0).toInt());
        a.setTimestamp(QDateTime::fromString(query.value(4).toString(), "yyyy-MM-dd HH:mm:ss"));
        a.setAcknowledged(query.value(5).toInt() == 1);
        list.append(a);
    }
    return list;
}

bool DatabaseManager::acknowledgeAlert(int id)
{
    QSqlQuery query;
    query.prepare("UPDATE alerts SET acknowledged = 1 WHERE id = :id");
    query.bindValue(":id", id);
    return query.exec();
}