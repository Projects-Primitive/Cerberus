#ifndef DEVICESVIEW_H
#define DEVICESVIEW_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QList>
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
    void applyFilter();
    void showPage();
    void goPrevious();
    void goNext();
    void showDetails();
    int selectedIndex() const;
    void setStatusOfSelected(const QString &status);
    void renameSelected();
    void selectByMac(const QString &mac);

    DatabaseManager *m_db;
    QTableWidget *m_table;
    QPushButton *m_scanButton;
    Watchdog *m_watchdog;

    QLineEdit *m_search;
    QPushButton *m_prevButton;
    QPushButton *m_nextButton;
    QLabel *m_pageLabel;

    QLabel *m_detailIp;
    QLabel *m_detailMac;
    QLabel *m_detailVendor;
    QLabel *m_detailName;
    QLabel *m_detailFirst;
    QLabel *m_detailLast;

    QPushButton *m_trustButton;
    QPushButton *m_blockButton;
    QLineEdit *m_nameEdit;
    QPushButton *m_renameButton;

    QList<Device> m_all;
    QList<Device> m_filtered;
    int m_page = 0;
    int m_pageSize = 10;
};

#endif // DEVICESVIEW_H