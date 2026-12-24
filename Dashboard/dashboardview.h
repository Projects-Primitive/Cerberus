#ifndef DASHBOARDVIEW_H
#define DASHBOARDVIEW_H

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>
#include <QWidget>
class QLabel;
class QListWidget;
class QShowEvent;

class DashboardView : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardView(QWidget *parent = nullptr);
    void refresh();   // database theke number gulo abar nibe
protected:
    void showEvent(QShowEvent *event) override;
private:
    QWidget *makeCard(const QString &title, const QString &color, QLabel **valueOut);
    QLabel *totalLabel = nullptr;
    QLabel *trustedLabel = nullptr;
    QLabel *unknownLabel = nullptr; //surute 0 rakhe jate garbage value na dei
    QLabel *alertsLabel = nullptr;
    QLabel *trapdoorLabel = nullptr;
    QLabel *bannedLabel = nullptr;
    QListWidget *alertList = nullptr;
    QListWidget *deviceList = nullptr;

signals: //dashboard nije kono signal dei nai

};

#endif // DASHBOARDVIEW_H
