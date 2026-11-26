#ifndef GATEKEEPERPAGE_H
#define GATEKEEPERPAGE_H

#include <QWidget>
#include <QString>
#include <QStringList>

class QLineEdit;
class QSpinBox;
class QPlainTextEdit;
class QTableWidget;

// Gatekeeper page: log file analyze kore brute force IP khuje ber kore
class GatekeeperPage : public QWidget
{
    Q_OBJECT
public:
    explicit GatekeeperPage(QWidget *parent = nullptr);

    // Reports page-er jonno
    int flaggedCount() const;
    int totalAttempts() const;
    QStringList flaggedIps() const;

signals:
    void banRequested(const QString &ip, const QString &reason);

private slots:
    void onBrowse();
    void onAnalyze();
    void onBan();

private:
    QLineEdit *logFileName;
    QSpinBox *failLogSpinBox;
    QSpinBox *timeSpinBox;
    QPlainTextEdit *logPreviewEdit;
    QTableWidget *ipTable;
};

#endif // GATEKEEPERPAGE_H
