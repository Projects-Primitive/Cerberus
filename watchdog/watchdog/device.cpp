#include "device.h"

Device::Device()
    : m_vendor("Unknown"),
    m_deviceName("Unknown"),
    m_status("Unknown")
{
}

Device::Device(const QString &ip, const QString &mac)
    : m_ip(ip),
    m_mac(mac),
    m_vendor("Unknown"),
    m_deviceName("Unknown"),
    m_status("Unknown"),
    m_firstSeen(QDateTime::currentDateTime()),
    m_lastSeen(QDateTime::currentDateTime())
{
}

QString Device::ip() const { return m_ip; }
QString Device::mac() const { return m_mac; }
QString Device::vendor() const { return m_vendor; }
QString Device::deviceName() const { return m_deviceName; }
QString Device::status() const { return m_status; }
QDateTime Device::firstSeen() const { return m_firstSeen; }
QDateTime Device::lastSeen() const { return m_lastSeen; }

void Device::setVendor(const QString &vendor) { m_vendor = vendor; }
void Device::setDeviceName(const QString &name) { m_deviceName = name; }
void Device::setStatus(const QString &status) { m_status = status; }
void Device::setLastSeen(const QDateTime &time) { m_lastSeen = time; }
void Device::setFirstSeen(const QDateTime &time) { m_firstSeen = time; }
