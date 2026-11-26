#ifndef ALERTSVIEW_H
#define ALERTSVIEW_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QList>
#include "databasemanager.h"

class AlertsView : public QWidget
{
    Q_OBJECT
public:
    explicit AlertsView(DatabaseManager *db, QWidget *parent = nullptr);
    void loadAlerts();

private:
    void acknowledgeSelected();

    DatabaseManager *m_db;
    QTableWidget *m_table;
    QPushButton *m_ackButton;
    QList<Alert> m_alerts;
};

#endif // ALERTSVIEW_H