#ifndef DEVICE_H
#define DEVICE_H

#include <QString>
#include <QDateTime>

class Device
{
public:
    Device();
    Device(const QString &ip, const QString &mac);

    QString ip() const;
    QString mac() const;
    QString vendor() const;
    QString deviceName() const;
    QString status() const;
    QDateTime firstSeen() const;
    QDateTime lastSeen() const;

    void setVendor(const QString &vendor);
    void setDeviceName(const QString &name);
    void setStatus(const QString &status);
    void setLastSeen(const QDateTime &time);
        void setFirstSeen(const QDateTime &time);

private:
    QString m_ip;
    QString m_mac;
    QString m_vendor;
    QString m_deviceName;
    QString m_status;
    QDateTime m_firstSeen;
    QDateTime m_lastSeen;
};

#endif // DEVICE_H
