#include "reportspage.h"
#include "gatekeeperpage.h"
#include "bannedpage.h"

#include <QLabel>
#include <QDateEdit>
#include <QGroupBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QTextDocument>
#include <QPdfWriter>
#include <QPageSize>
#include <QSet>
#include <QDate>
#include <QSqlQuery>
#include <QVariant>

//  REPORTS PAGE-ER SHOB COLOR EKHANE CHANGE KORUN
static const QString kReportsStyle = R"(
    QWidget#reportsPage { background-color: #0b1220; }

    QGroupBox, QLabel, QDateEdit, QPushButton { color: #e6edf7; font-size: 10pt; }
    QLabel { background: transparent; }

    QLabel#reportsTitleLabel { color: #e6edf7; font-size: 18pt; font-weight: bold; }
    QLabel#reportsSubLabel   { color: #8a97ad; }

    QGroupBox { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; margin-top: 14px; padding: 12px; font-weight: bold; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #4da3ff; }

    QDateEdit { background-color: #0a1424; border: 1px solid #1c2a44; border-radius: 6px; padding: 6px; }

    QPushButton { background-color: #16233b; border: 1px solid #1c2a44; border-radius: 6px; padding: 8px 14px; }

    QPushButton#generateButton { background-color: #1a73e8; border: none; color: white; }
    QPushButton#generateButton:hover { background-color: #3b8cff; }
    QPushButton#generateButton:pressed { background-color: #1357b5; }

    QPushButton#exportCsvButton { background-color: #1e9e5a; border: none; color: white; }
    QPushButton#exportCsvButton:hover { background-color: #27c070; }
    QPushButton#exportCsvButton:pressed { background-color: #157a45; }

    QPushButton#exportPdfButton { background-color: #7c4dff; border: none; color: white; }
    QPushButton#exportPdfButton:hover { background-color: #9370ff; }
    QPushButton#exportPdfButton:pressed { background-color: #5a35c9; }

    QLabel#totalEventsLabel, QLabel#alertsLabel, QLabel#bruteForceLabel,
    QLabel#trapdoorHitsLabel, QLabel#uniqueIpsLabel, QLabel#bannedIpsLabel
    {
        background-color: #16233b; border: 1px solid #1c2a44; border-radius: 8px;
        padding: 12px; font-size: 12pt; font-weight: bold;
    }
)";

static const QStringList kMetricNames = {"Total Events", "Alerts", "Brute Force", "Trapdoor Hits", "Unique IPs", "Banned IPs"};

static QString csvEscape(QString s)
{
    if (s.contains(',') || s.contains('"') || s.contains('\n'))
    {
        s.replace("\"", "\"\"");
        return "\"" + s + "\"";
    }
    return s;
}

static QString labelValue(QLabel *label)
{
    return label->text().section(": ", 1);
}

static QLabel *makeMetric(const QString &objectName, const QString &text)
{
    auto *l = new QLabel(text);
    l->setObjectName(objectName);
    l->setMinimumHeight(70);
    l->setAlignment(Qt::AlignCenter);
    return l;
}

ReportsPage::ReportsPage(GatekeeperPage *gate, BannedPage *banned, QWidget *parent)
    : QWidget(parent)
    , gatePage(gate)
    , bannedPage(banned)
{
    setObjectName("reportsPage");
    setAttribute(Qt::WA_StyledBackground, true);

    // ---------- Title ----------
    auto *title = new QLabel("Reports");
    title->setObjectName("reportsTitleLabel");
    auto *sub = new QLabel("Generate and export security reports");
    sub->setObjectName("reportsSubLabel");

    // ---------- Date range + Generate ----------
    fromDateEdit = new QDateEdit(QDate::currentDate().addDays(-7));
    fromDateEdit->setCalendarPopup(true);
    fromDateEdit->setDisplayFormat("dd-MM-yyyy");
    fromDateEdit->setMinimumWidth(145);

    toDateEdit = new QDateEdit(QDate::currentDate());
    toDateEdit->setCalendarPopup(true);
    toDateEdit->setDisplayFormat("dd-MM-yyyy");
    toDateEdit->setMinimumWidth(145);

    auto *generateButton = new QPushButton("Generate Report");
    generateButton->setObjectName("generateButton");

    auto *top = new QHBoxLayout;
    top->addWidget(fromDateEdit);
    top->addWidget(toDateEdit);
    top->addWidget(generateButton);
    top->addStretch();

    // ---------- Summary box ----------
    auto *summaryBox = new QGroupBox("Summary");
    summaryBox->setObjectName("summaryBox");

    totalEventsLabel  = makeMetric("totalEventsLabel",  "Total Events: 0");
    alertsLabel       = makeMetric("alertsLabel",       "Alerts: 0");
    bruteForceLabel   = makeMetric("bruteForceLabel",   "Brute Force: 0");
    trapdoorHitsLabel = makeMetric("trapdoorHitsLabel", "Trapdoor Hits: 0");
    uniqueIpsLabel    = makeMetric("uniqueIpsLabel",    "Unique IPs: 0");
    bannedIpsLabel    = makeMetric("bannedIpsLabel",    "Banned IPs: 0");

    auto *sg = new QGridLayout(summaryBox);
    sg->addWidget(totalEventsLabel,  0, 0);
    sg->addWidget(alertsLabel,       0, 1);
    sg->addWidget(bruteForceLabel,   0, 2);
    sg->addWidget(trapdoorHitsLabel, 1, 0);
    sg->addWidget(uniqueIpsLabel,    1, 1);
    sg->addWidget(bannedIpsLabel,    1, 2);
    sg->setSpacing(12);

    // ---------- Export box ----------
    auto *exportBox = new QGroupBox("Export");
    exportBox->setObjectName("exportBox");

    auto *exportCsvButton = new QPushButton("Export CSV");
    exportCsvButton->setObjectName("exportCsvButton");
    auto *exportPdfButton = new QPushButton("Export PDF");
    exportPdfButton->setObjectName("exportPdfButton");

    auto *ev = new QVBoxLayout(exportBox);
    ev->addWidget(exportCsvButton);
    ev->addWidget(exportPdfButton);
    ev->addStretch();

    // ---------- Page layout ----------
    auto *mid = new QHBoxLayout;
    mid->addWidget(summaryBox, 3);
    mid->addWidget(exportBox, 1);

    auto *rv = new QVBoxLayout(this);
    rv->addWidget(title);
    rv->addWidget(sub);
    rv->addLayout(top);
    rv->addLayout(mid);
    rv->addStretch();

    // ---------- Style + signals ----------
    setStyleSheet(kReportsStyle);

    connect(generateButton,  &QPushButton::clicked, this, &ReportsPage::onGenerate);
    connect(exportCsvButton, &QPushButton::clicked, this, &ReportsPage::onExportCsv);
    connect(exportPdfButton, &QPushButton::clicked, this, &ReportsPage::onExportPdf);
}

QList<QLabel *> ReportsPage::metricLabels() const
{
    return {totalEventsLabel, alertsLabel, bruteForceLabel, trapdoorHitsLabel, uniqueIpsLabel, bannedIpsLabel};
}

void ReportsPage::onGenerate()
{
    QDate from = fromDateEdit->date();
    QDate to   = toDateEdit->date();
    if (from > to)
    {
        QMessageBox::warning(this, "Invalid Date", "'From' date cannot be after 'To' date.");
        return;
    }

    int totalEvents = gatePage->totalAttempts();
    int bruteForce  = gatePage->flaggedCount();

    QSet<QString> uniqueIps;
    for (const QString &ip : gatePage->flaggedIps())
        uniqueIps.insert(ip);
    for (const QString &ip : bannedPage->allIps())
        uniqueIps.insert(ip);

    int banned = bannedPage->activeBannedBetween(from, to);

    totalEventsLabel->setText("Total Events: " + QString::number(totalEvents));
    alertsLabel->setText("Alerts: " + QString::number(bruteForce));
    bruteForceLabel->setText("Brute Force: " + QString::number(bruteForce));
    int trapHits = 0;
    QSqlQuery q;
    q.prepare("SELECT COUNT(*) FROM trapdoor_hits WHERE date(time) BETWEEN ? AND ?");
    q.addBindValue(from.toString("yyyy-MM-dd"));
    q.addBindValue(to.toString("yyyy-MM-dd"));
    if (q.exec() && q.next())
        trapHits = q.value(0).toInt();
    trapdoorHitsLabel->setText("Trapdoor Hits: " + QString::number(trapHits));
    uniqueIpsLabel->setText("Unique IPs: " + QString::number(uniqueIps.size()));
    bannedIpsLabel->setText("Banned IPs: " + QString::number(banned));

    QMessageBox::information(this, "Report Generated","Report generated for " + from.toString("dd-MM-yyyy") + " to " + to.toString("dd-MM-yyyy"));
}

void ReportsPage::onExportCsv()
{
    QString path = QFileDialog::getSaveFileName(this, "Export CSV", "security_report.csv", "CSV Files (*.csv)");
    if (path.isEmpty())
        return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Error", "Cannot save file: " + f.errorString());
        return;
    }

    QTextStream out(&f);
    out << "Security Report\n";
    out << "From," << fromDateEdit->date().toString("dd-MM-yyyy") << "\n";
    out << "To," << toDateEdit->date().toString("dd-MM-yyyy") << "\n\n";

    out << "Metric,Value\n";
    const QList<QLabel *> labels = metricLabels();
    for (int i = 0; i < labels.size(); ++i)
        out << kMetricNames[i] << "," << labelValue(labels[i]) << "\n";

    out << "\nBanned IP List\n";
    out << "IP Address,Reason,Added At,Status\n";
    for (const QStringList &row : bannedPage->rows())
    {
        for (int c = 0; c < 4; ++c)
            out << csvEscape(row[c]) << (c < 3 ? "," : "\n");
    }

    QMessageBox::information(this, "Exported", "Report saved to:\n" + path);
}

void ReportsPage::onExportPdf()
{
    QString path = QFileDialog::getSaveFileName(this, "Export PDF", "security_report.pdf", "PDF Files (*.pdf)");
    if (path.isEmpty())
        return;

    QString html = "<h1>Security Report</h1>";
    html += "<p>From: " + fromDateEdit->date().toString("dd-MM-yyyy") + " &nbsp; To: " + toDateEdit->date().toString("dd-MM-yyyy") + "</p>";

    html += "<h2>Summary</h2><table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    const QList<QLabel *> labels = metricLabels();
    for (int i = 0; i < labels.size(); ++i)
        html += "<tr><td>" + kMetricNames[i] + "</td><td>" + labelValue(labels[i]) + "</td></tr>";
    html += "</table>";

    html += "<h2>Banned IP List</h2><table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    html += "<tr><th>IP Address</th><th>Reason</th><th>Added At</th><th>Status</th></tr>";
    for (const QStringList &row : bannedPage->rows())
    {
        html += "<tr>";
        for (int c = 0; c < 4; ++c)
            html += "<td>" + row[c].toHtmlEscaped() + "</td>";
        html += "</tr>";
    }
    html += "</table>";

    QTextDocument doc;
    doc.setHtml(html);

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    doc.print(&writer);

    QMessageBox::information(this, "Exported", "Report saved to:\n" + path);
}
