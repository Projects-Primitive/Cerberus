#ifndef DEVICESVIEW_H
#define DEVICESVIEW_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include "databasemanager.h"
#include "watchdog.h"

class DevicesView : public QWidget
{
    Q_OBJECT
public:
    explicit DevicesView(DatabaseManager *db, QWidget *parent = nullptr);
    void loadDevices();

private:
    void startScan();
    void onDeviceFound(const Device &found);
    void onScanFinished(int count);

    DatabaseManager *m_db;
    QTableWidget *m_table;
    QPushButton *m_scanButton;
    Watchdog *m_watchdog;
};

#endif // DEVICESVIEW_H