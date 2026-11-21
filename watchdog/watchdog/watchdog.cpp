#include <QHostInfo>
#include "watchdog.h"
#include <QProcess>
#include <QRegularExpression>
#include <QList>

Watchdog::Watchdog(QObject *parent)
    : Scanner(parent)
{
}

QString Watchdog::name() const
{
    return "Watchdog";
}

void Watchdog::start()
{
    pingSweep();
    QString output = readArpTable();

    QRegularExpression pattern(R"((\d{1,3}(?:\.\d{1,3}){3})\s+([0-9a-fA-F]{2}(?:-[0-9a-fA-F]{2}){5})\s+dynamic)");

    int count = 0;
    QRegularExpressionMatchIterator it = pattern.globalMatch(output);
    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        QString ip = match.captured(1);
        QString mac = match.captured(2).toUpper().replace("-", ":");
        Device device(ip, mac);

        QHostInfo info = QHostInfo::fromName(ip);
        if (info.error() == QHostInfo::NoError
            && !info.hostName().isEmpty()
            && info.hostName() != ip) {
            device.setDeviceName(info.hostName());
        }

        emit deviceFound(device);
        count++;
    }
    emit scanFinished(count);
}

void Watchdog::pingSweep()
{
    QString prefix = "192.168.1.";
    QList<QProcess*> pings;

    for (int i = 1; i <= 254; i++) {
        QProcess *p = new QProcess(this);
        p->start("ping", QStringList() << "-n" << "1" << "-w" << "1000" << prefix + QString::number(i));
        pings.append(p);
    }

    for (QProcess *p : pings) {
        p->waitForFinished();
        p->deleteLater();
    }
}

QString Watchdog::readArpTable()
{
    QProcess process;
    process.start("arp", QStringList() << "-a");
    process.waitForFinished();
    return process.readAllStandardOutput();
}