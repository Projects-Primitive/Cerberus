#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "scanner.h"
#include "device.h"
#include <QMap>

class Watchdog : public Scanner
{
    Q_OBJECT
public:
    explicit Watchdog(QObject *parent = nullptr);

    void start() override;
    QString name() const override;

signals:
    void deviceFound(const Device &device);
    void scanFinished(int count);

private:
    void pingSweep();
    QString readArpTable();
    QString lookupVendor(const QString &mac) const;

    QMap<QString, QString> m_vendors;
};

#endif // WATCHDOG_H