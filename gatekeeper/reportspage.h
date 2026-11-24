#ifndef REPORTSPAGE_H
#define REPORTSPAGE_H

#include <QWidget>
#include <QList>

class QLabel;
class QDateEdit;
class GatekeeperPage;
class BannedPage;

// Reports page: summary generate kore, CSV / PDF export kore
class ReportsPage : public QWidget
{
    Q_OBJECT
public:
    ReportsPage(GatekeeperPage *gate, BannedPage *banned, QWidget *parent = nullptr);

private slots:
    void onGenerate();
    void onExportCsv();
    void onExportPdf();

private:
    QList<QLabel *> metricLabels() const;

    GatekeeperPage *gatePage;
    BannedPage *bannedPage;

    QDateEdit *fromDateEdit;
    QDateEdit *toDateEdit;
    QLabel *totalEventsLabel;
    QLabel *alertsLabel;
    QLabel *bruteForceLabel;
    QLabel *trapdoorHitsLabel;
    QLabel *uniqueIpsLabel;
    QLabel *bannedIpsLabel;
};

#endif // REPORTSPAGE_H
