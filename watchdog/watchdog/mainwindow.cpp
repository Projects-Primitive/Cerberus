#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "watchdog.h"
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    Watchdog *watchdog = new Watchdog(this);

    connect(watchdog, &Watchdog::deviceFound, this, [](const Device &d) {
        qDebug() << "Found:" << d.ip() << d.mac() << d.vendor() << d.status();
    });

    connect(watchdog, &Watchdog::scanFinished, this, [](int count) {
        qDebug() << "Scan finished. Devices:" << count;
    });

    watchdog->start();
}

MainWindow::~MainWindow()
{
    delete ui;
}