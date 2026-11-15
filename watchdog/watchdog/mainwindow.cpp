#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "watchdog.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    m_db.open("cerberus.db");
    m_db.createTables();

    m_db.addVendor("C8E7D8", "My Router (test)");

    Watchdog *watchdog = new Watchdog(this);

    connect(watchdog, &Watchdog::deviceFound, this, [this](const Device &found) {
        Device d = found;
        QString prefix = d.mac().left(8).remove(":");
        d.setVendor(m_db.findVendor(prefix));

        bool isNew = m_db.saveDevice(d);
        if (isNew) {
            m_db.addAlert("Unknown Device",
                          "New device connected: " + d.ip() + " (" + d.mac() + ")",
                          "High");
            qDebug() << "NEW device saved + alert created:" << d.ip() << d.mac() << d.vendor();
        } else {
            qDebug() << "Known device updated:" << d.ip() << d.mac() << d.vendor();
        }
    });

    connect(watchdog, &Watchdog::scanFinished, this, [this](int count) {
        qDebug() << "Scan finished. Devices:" << count
                 << "Alerts in database:" << m_db.alertCount();
    });

    watchdog->start();
}

MainWindow::~MainWindow()
{
    delete ui;
}