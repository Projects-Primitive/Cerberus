#ifndef WATCHDOG_H
#define WATCHDOG_H

#include "scanner.h"
#include "device.h"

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
};

#endif // WATCHDOG_H