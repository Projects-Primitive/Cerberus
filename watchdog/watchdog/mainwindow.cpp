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

    Watchdog *watchdog = new Watchdog(this);

    connect(watchdog, &Watchdog::deviceFound, this, [this](const Device &d) {
        bool isNew = m_db.saveDevice(d);
        if (isNew) {
            m_db.addAlert("Unknown Device",
                          "New device connected: " + d.ip() + " (" + d.mac() + ")",
                          "High");
            qDebug() << "NEW device saved + alert created:" << d.ip() << d.mac();
        } else {
            qDebug() << "Known device updated:" << d.ip() << d.mac();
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