#include "gatekeeperpage.h"
#include "pagehelpers.h"

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QMap>
#include <QList>
#include <QTime>
#include <algorithm>

// =====================================================================
//  GATEKEEPER PAGE-ER SHOB COLOR EKHANE CHANGE KORUN
// =====================================================================
static const QString kGatekeeperStyle = R"(
    QWidget#gatekeeperPage { background-color: #0b1220; }

    QGroupBox, QLabel, QLineEdit, QSpinBox, QPlainTextEdit, QPushButton { color: #e6edf7; font-size: 10pt; }
    QLabel { background: transparent; }

    QGroupBox { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; margin-top: 14px; padding: 12px; font-weight: bold; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #4da3ff; }
    QGroupBox#logAnalysisBox::title { color: #4da3ff; }
    QGroupBox#detectedBox::title    { color: #4da3ff; }
    QGroupBox#previewBox::title     { color: #4da3ff; }

    QLineEdit, QSpinBox, QPlainTextEdit { background-color: #0a1424; border: 1px solid #1c2a44; border-radius: 6px; padding: 6px; }

    QPushButton { background-color: #16233b; border: 1px solid #1c2a44; border-radius: 6px; padding: 8px 14px; }
    QPushButton:hover { background-color: #1d3052; }
    QPushButton:pressed { background-color: #0f1a2e; }

    QPushButton#analyzeButton, QPushButton#browseButton { background-color: #1a73e8; border: none; color: white; }
    QPushButton#analyzeButton:hover, QPushButton#browseButton:hover { background-color: #3b8cff; }
    QPushButton#analyzeButton:pressed, QPushButton#browseButton:pressed { background-color: #1357b5; }

    QPushButton#banButton { background-color: #c62839; border: none; color: white; }
    QPushButton#banButton:hover { background-color: #e03548; }
    QPushButton#banButton:pressed { background-color: #8f1b29; }

    QTableWidget { color: #e6edf7; font-size: 10pt; background-color: #0a1424; border: 1px solid #1c2a44; gridline-color: #16233b; selection-background-color: #1a3a66; }
)";

GatekeeperPage::GatekeeperPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("gatekeeperPage");
    setAttribute(Qt::WA_StyledBackground, true);

    // ---------- Log Analysis box ----------
    auto *logBox = new QGroupBox("Log Analysis");
    logBox->setObjectName("logAnalysisBox");

    logFileName = new QLineEdit;
    logFileName->setPlaceholderText("Select a log file...");
    auto *browseButton = new QPushButton("Browse");
    browseButton->setObjectName("browseButton");

    failLogSpinBox = new QSpinBox;
    failLogSpinBox->setRange(1, 1000);
    failLogSpinBox->setValue(5);

    timeSpinBox = new QSpinBox;
    timeSpinBox->setRange(1, 86400);
    timeSpinBox->setValue(60);
    timeSpinBox->setSuffix(" sec");

    auto *analyzeButton = new QPushButton("Analyze Log");
    analyzeButton->setObjectName("analyzeButton");

    auto *lg = new QGridLayout(logBox);
    lg->addWidget(new QLabel("Log File:"), 0, 0);
    lg->addWidget(logFileName, 0, 1);
    lg->addWidget(browseButton, 0, 2);
    lg->addWidget(new QLabel("Failed attempts:"), 1, 0);
    lg->addWidget(failLogSpinBox, 1, 1, 1, 2);
    lg->addWidget(new QLabel("Time window:"), 2, 0);
    lg->addWidget(timeSpinBox, 2, 1, 1, 2);
    lg->addWidget(analyzeButton, 3, 0, 1, 3);

    // ---------- Detected IPs box ----------
    auto *detectedBox = new QGroupBox("Detected IPs");
    detectedBox->setObjectName("detectedBox");

    ipTable = new QTableWidget;
    ipTable->setColumnCount(3);
    ipTable->setHorizontalHeaderLabels({"IP Address", "Attempts", "Time"});
    setupTable(ipTable);

    auto *banButton = new QPushButton("Add to Banned List");
    banButton->setObjectName("banButton");

    auto *dv = new QVBoxLayout(detectedBox);
    dv->addWidget(ipTable);
    dv->addWidget(banButton);

    // ---------- Log Preview box ----------
    auto *previewBox = new QGroupBox("Log Preview");
    previewBox->setObjectName("previewBox");

    logPreviewEdit = new QPlainTextEdit;
    logPreviewEdit->setReadOnly(true);

    auto *pv = new QVBoxLayout(previewBox);
    pv->addWidget(logPreviewEdit);

    // ---------- Page layout ----------
    auto *g = new QGridLayout(this);
    g->addWidget(logBox,      0, 0);
    g->addWidget(detectedBox, 0, 1);
    g->addWidget(previewBox,  1, 0, 1, 2);

    // ---------- Style + signals ----------
    setStyleSheet(kGatekeeperStyle);
    styleHeader(ipTable);

    connect(browseButton,  &QPushButton::clicked, this, &GatekeeperPage::onBrowse);
    connect(analyzeButton, &QPushButton::clicked, this, &GatekeeperPage::onAnalyze);
    connect(banButton,     &QPushButton::clicked, this, &GatekeeperPage::onBan);
}

int GatekeeperPage::flaggedCount() const
{
    return ipTable->rowCount();
}

int GatekeeperPage::totalAttempts() const
{
    int total = 0;
    for (int i = 0; i < ipTable->rowCount(); ++i)
        total += cellText(ipTable, i, 1).toInt();
    return total;
}

QStringList GatekeeperPage::flaggedIps() const
{
    QStringList ips;
    for (int i = 0; i < ipTable->rowCount(); ++i)
        ips << cellText(ipTable, i, 0);
    return ips;
}

void GatekeeperPage::onBrowse()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Open Log File", "", "Log Files (*.log *.txt);;All Files (*.*)");
    if (!filePath.isEmpty())
        logFileName->setText(filePath);
}

void GatekeeperPage::onAnalyze()
{
    QString filePath = logFileName->text();
    if (filePath.isEmpty())
    {
        QMessageBox::warning(this, "No File", "Please select a log file first!");
        return;
    }
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QMessageBox::warning(this, "Error", "Cannot open file: " + file.errorString());
        return;
    }

    static const QRegularExpression re("^\\w{3}\\s+(\\d+)\\s+(\\d{2}:\\d{2}:\\d{2}).*Failed password.*from\\s+(\\d+\\.\\d+\\.\\d+\\.\\d+)");

    QMap<QString, QList<int>> times;
    QMap<QString, QString> lastAttemptTime;
    QStringList allLines;

    QTextStream in(&file);
    while (!in.atEnd())
    {
        QString line = in.readLine();

        QRegularExpressionMatch m = re.match(line);
        if (!m.hasMatch())
            continue;

        allLines << line;   // shudhu "Failed password" line preview e jabe

        int day = m.captured(1).toInt();
        QString timeStr = m.captured(2);
        QString ip = m.captured(3);

        QTime t = QTime::fromString(timeStr, "hh:mm:ss");
        int sec = day * 86400 + t.hour() * 3600 + t.minute() * 60 + t.second();

        times[ip].append(sec);
        lastAttemptTime[ip] = timeStr;
    }

    file.close();
    logPreviewEdit->setPlainText(allLines.join('\n'));

    int threshold = failLogSpinBox->value();
    int windowSec = timeSpinBox->value();

    ipTable->setRowCount(0);

    for (auto it = times.begin(); it != times.end(); ++it)
    {
        QList<int> list = it.value();
        std::sort(list.begin(), list.end());
        int total = list.size();

        bool attack = false;
        for (int i = 0; i + threshold - 1 < total; ++i)
        {
            if (list[i + threshold - 1] - list[i] <= windowSec)
            {
                attack = true;
                break;
            }
        }
        if (attack)
        {
            int row = ipTable->rowCount();
            ipTable->insertRow(row);
            ipTable->setItem(row, 0, makeItem(it.key()));
            ipTable->setItem(row, 1, makeItem(QString::number(total)));
            ipTable->setItem(row, 2, makeItem(lastAttemptTime[it.key()]));
        }
    }

    QMessageBox::information(this, "Done", "Log analysis complete! Check the table.");
}

void GatekeeperPage::onBan()
{
    int row = ipTable->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, "Selection Error", "Please select an IP address from the table first!");
        return;
    }
    // Banned page ei signal dhore ban korbe
    emit banRequested(cellText(ipTable, row, 0), "Brute Force Attack");
}
