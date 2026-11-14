#include <QMap>
#include <QRegularExpression>
#include <QProcess>
#include <QDebug>
#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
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
    QProcess process;
    process.start("arp", QStringList() << "-a");
    process.waitForFinished();
    QString output = process.readAllStandardOutput();
    QRegularExpression pattern(R"((\d{1,3}(?:\.\d{1,3}){3})\s+([0-9a-fA-F]{2}(?:-[0-9a-fA-F]{2}){5})\s+dynamic)");

    QRegularExpressionMatchIterator it = pattern.globalMatch(output);
    while (it.hasNext()) {
        QMap<QString, QString> vendors;
        vendors["C8E7D8"] = "My Router (test)";
        QRegularExpressionMatch match = it.next();
        QString ip = match.captured(1);
        QString mac = match.captured(2).toUpper().replace("-", ":");
        QString oui = mac.left(8).remove(":");
        QString vendor = vendors.value(oui, "Unknown");
        qDebug() << "IP:" << ip << "MAC:" << mac << "Vendor:" << vendor;
}
}

MainWindow::~MainWindow()
{
    delete ui;
}
