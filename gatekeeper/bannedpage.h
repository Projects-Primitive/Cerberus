#ifndef BANNEDPAGE_H
#define BANNEDPAGE_H

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QList>
#include <QDate>

class QTableWidget;

// Banned IPs page: ban kora IP-r list, add / ban / unban, file-e save
class BannedPage : public QWidget
{
    Q_OBJECT
public:
    explicit BannedPage(QWidget *parent = nullptr);
    ~BannedPage() override;

    // Reports page-er jonno
    QStringList allIps() const;
    int activeBannedBetween(const QDate &from, const QDate &to) const;
    QList<QStringList> rows() const;   // protita row: IP, Reason, Added At, Status

public slots:
    // Gatekeeper page theke ban request ashle ei slot chole
    void banIp(const QString &ip, const QString &reason);

private slots:
    void onAddIp();
    void unbanSelected();

private:
    bool addRow(const QString &ip, const QString &reason);
    void colorStatus();
    void refreshActions();
    void save();
    void load();
    static QString filePath();

    QTableWidget *table;
};

#endif // BANNEDPAGE_H
