#include "dashboardview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSqlQuery>
#include <QFrame>
#include <QListWidget>
#include <QPushButton>
#include <QStringList>
#include <QFile>
#include <QTextStream>
#include <QStandardPaths>
QWidget *DashboardView::makeCard(const QString &title, const QString &color, QLabel **valueOut)
{
    QFrame *card = new QFrame; //card banai khali
    card->setMinimumHeight(100);
    card->setStyleSheet("QFrame { background-color: #0f1729; border: 1px solid #1f2937;"
                        "border-radius: 10px; }"
                        "QLabel { border: none; background: transparent; }");

    QVBoxLayout *lay = new QVBoxLayout(card);

    //==card er uporer likher colour=====
    QLabel *titleLabel = new QLabel(title); //card er uporer likha
    titleLabel->setStyleSheet("color: #9ca3af; font-size: 12px;");

    QLabel *value = new QLabel("0");
    value->setStyleSheet("color: " + color + "; font-size: 32px; font-weight: bold;");

    lay->addWidget(titleLabel);
    lay->addWidget(value);

    *valueOut = value;
    return card;
}
DashboardView::DashboardView(QWidget *parent)
    : QWidget{parent}
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this); //this mane ei dashboard er page

    //===========Dashboard likha page er title================
    QLabel *title = new QLabel("Dashboard");
    title->setStyleSheet("font-size: 24px; font-weight: bold;");
    mainLayout->addWidget(title);

    QLabel *subtitle = new QLabel("Overview of your network security status");
    subtitle->setStyleSheet("color: #9ca3af;");
    mainLayout->addWidget(subtitle);

    //===card er vitorer number er colour=====
    QHBoxLayout *cardRow = new QHBoxLayout; //H=horizontal
    cardRow->addWidget(makeCard("Total Devices",   "#3b82f6", &totalLabel));
    cardRow->addWidget(makeCard("Trusted Devices", "#22c55e", &trustedLabel));
    cardRow->addWidget(makeCard("Unknown Devices", "#ef4444", &unknownLabel));
    cardRow->addWidget(makeCard("Active Alerts",   "#f59e0b", &alertsLabel));
    cardRow->addWidget(makeCard("Trapdoor Hits",   "#a855f7", &trapdoorLabel));
    cardRow->addWidget(makeCard("Banned IPs",      "#ef4444", &bannedLabel));
    mainLayout->addLayout(cardRow);

    //===Alerets===
    QLabel *alertsTitle = new QLabel("Recent Alerts");
    alertsTitle->setStyleSheet("font-size: 16px; font-weight: bold; margin-top: 12px;");
    mainLayout->addWidget(alertsTitle);

    alertList = new QListWidget;
    alertList->setStyleSheet("QListWidget { background: #0f172a; border: 1px solid #1e293b; border-radius: 8px; padding: 6px; } QListWidget::item { padding: 6px; }");
    mainLayout->addWidget(alertList);

    //===Device===
    QLabel *devicesTitle = new QLabel("Recent Devices");
    devicesTitle->setStyleSheet("font-size: 16px; font-weight: bold; margin-top: 12px;");
    mainLayout->addWidget(devicesTitle); //padding=likher majher faka jaiga

    deviceList = new QListWidget;
    deviceList->setStyleSheet("QListWidget { background: #0f172a; border: 1px solid #1e293b; border-radius: 8px; padding: 6px; } QListWidget::item { padding: 6px; }");
    mainLayout->addWidget(deviceList);


    refresh();
    mainLayout->addStretch();
}
void DashboardView::refresh()
{
    //agr database er info niya
    QSqlDatabase db = QSqlDatabase::database();
    //database bondho thakle function theke ber hoye jai
    if (!db.isOpen()) return;

    //=====Database er sathe dashboard er connection======
    QSqlQuery q(db);//q=variable,q variable er sahajje sql database ke question kore

    if (q.exec("SELECT COUNT(*) FROM devices") && q.next())
        totalLabel->setText(q.value(0).toString());

    if (q.exec("SELECT COUNT(*) FROM devices WHERE trusted = 1") && q.next())
        trustedLabel->setText(q.value(0).toString());

    if (q.exec("SELECT COUNT(*) FROM devices WHERE trusted = 0") && q.next())
        unknownLabel->setText(q.value(0).toString());

    if (q.exec("SELECT COUNT(*) FROM alerts WHERE acknowledged = 0") && q.next())
        alertsLabel->setText(q.value(0).toString());

    if (q.exec("SELECT COUNT(*) FROM alerts WHERE type = 'Trapdoor Hit'") && q.next())
        trapdoorLabel->setText(q.value(0).toString());

    alertList->clear(); //box khali kore jate 2 ber na dekhai eki jinish
    if (q.exec("SELECT type, message, timestamp FROM alerts ORDER BY id DESC LIMIT 5")) {
        while (q.next()) {
            alertList->addItem(q.value(2).toString() + "  |  " + q.value(0).toString() + "  |  " + q.value(1).toString());
        }
    }

    //===Banned er sathe CSV connection====
    //banned data database theke ashe na samiar CSV file theke ashe
    int bannedCount = 0;
    QFile bf(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/banned_ips.csv");
    if (bf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&bf);
        while (!in.atEnd()) {
            QStringList parts = in.readLine().split(',');
            if (parts.size() >= 4 && parts[3].trimmed() == "Active")
                bannedCount++;
        }
    }
    bannedLabel->setText(QString::number(bannedCount));

    deviceList->clear();
    if (q.exec("SELECT ip, mac, status, last_seen FROM devices ORDER BY last_seen DESC LIMIT 5")) {
        while (q.next()) {
            deviceList->addItem(q.value(0).toString() + "  |  " + q.value(1).toString() + "  |  " + q.value(2).toString() + "  |  " + q.value(3).toString());
        }
    }
}
//new data update kore
void DashboardView::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}