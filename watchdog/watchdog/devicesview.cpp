#include "devicesview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>
#include <QCoreApplication>

DevicesView::DevicesView(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Network Devices");
    title->setObjectName("pageTitle");
    QLabel *subtitle = new QLabel("View and manage devices connected to your network");
    subtitle->setObjectName("pageSubtitle");

    m_scanButton = new QPushButton("Scan Network");
    m_scanButton->setObjectName("scanButton");

    QVBoxLayout *titles = new QVBoxLayout;
    titles->addWidget(title);
    titles->addWidget(subtitle);

    QHBoxLayout *top = new QHBoxLayout;
    top->addLayout(titles);
    top->addStretch();
    top->addWidget(m_scanButton);
    layout->addLayout(top);

    m_table = new QTableWidget;
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"IP Address", "MAC Address", "Vendor",
                                        "Device Name", "Status", "First Seen", "Last Seen"});
    m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table);

    m_watchdog = new Watchdog(this);
    connect(m_scanButton, &QPushButton::clicked, this, &DevicesView::startScan);
    connect(m_watchdog, &Watchdog::deviceFound, this, &DevicesView::onDeviceFound);
    connect(m_watchdog, &Watchdog::scanFinished, this, &DevicesView::onScanFinished);

    loadDevices();
}

void DevicesView::loadDevices()
{
    QList<Device> devices = m_db->allDevices();
    m_table->setRowCount(devices.size());

    for (int row = 0; row < devices.size(); row++) {
        const Device &d = devices[row];

        m_table->setItem(row, 0, new QTableWidgetItem(d.ip()));
        m_table->setItem(row, 1, new QTableWidgetItem(d.mac()));
        m_table->setItem(row, 2, new QTableWidgetItem(d.vendor()));
        m_table->setItem(row, 3, new QTableWidgetItem(d.deviceName()));

        QTableWidgetItem *statusItem = new QTableWidgetItem(d.status());
        if (d.status() == "Trusted")
            statusItem->setForeground(QColor("#22c55e"));
        else
            statusItem->setForeground(QColor("#ef4444"));
        m_table->setItem(row, 4, statusItem);

        m_table->setItem(row, 5, new QTableWidgetItem(d.firstSeen().toString("yyyy-MM-dd HH:mm")));
        m_table->setItem(row, 6, new QTableWidgetItem(d.lastSeen().toString("yyyy-MM-dd HH:mm")));
    }
}

void DevicesView::startScan()
{
    m_scanButton->setText("Scanning...");
    m_scanButton->setEnabled(false);
    QCoreApplication::processEvents();
    m_watchdog->start();
}

void DevicesView::onDeviceFound(const Device &found)
{
    Device d = found;
    QString prefix = d.mac().left(8).remove(":");
    d.setVendor(m_db->findVendor(prefix));

    bool isNew = m_db->saveDevice(d);
    if (isNew) {
        m_db->addAlert("Unknown Device",
                       "New device connected: " + d.ip() + " (" + d.mac() + ")",
                       "High");
    }
}

void DevicesView::onScanFinished(int count)
{
    Q_UNUSED(count);
    loadDevices();
    m_scanButton->setText("Scan Network");
    m_scanButton->setEnabled(true);
}