#include "gatekeeperview.h"
#include "ui_gatekeeperview.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QMap>
#include <QList>
#include <QSet>
#include <QTime>
#include <QDate>
#include <QDateTime>
#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QListWidget>
#include <QBoxLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QLabel>
#include <QLineEdit>
#include <QStandardPaths>
#include <QDir>
#include <QPdfWriter>
#include <QTextDocument>
#include <QPageSize>
#include <QColor>
#include <QPalette>
#include <QFont>
#include <algorithm>

static QString cellText(QTableWidget *table, int row, int col)
{
    QTableWidgetItem *it = table->item(row, col);
    return it ? it->text() : QString();
}
static QTableWidgetItem *makeItem(const QString &text)
{
    auto *it = new QTableWidgetItem(text);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    return it;
}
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
static void colorStatus(QTableWidget *table)
{
    for (int i = 0; i < table->rowCount(); ++i)
    {
        QTableWidgetItem *it = table->item(i, 3);
        if (!it)
            continue;
        bool active = (it->text() == "Active");
it->setForeground(active ? QColor("#2ecc71") : QColor("#ff5c6c"));
        it->setBackground(active ? QColor("#12382a") : QColor("#3d1a22"));
        it->setTextAlignment(Qt::AlignCenter);
    }
}
static bool addBannedRow(QTableWidget *table, const QString &ip, const QString &reason)
{
    const QString now = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm");

    for (int i = 0; i < table->rowCount(); ++i)
    {
        if (cellText(table, i, 0) != ip)
            continue;

        if (cellText(table, i, 3) == "Inactive")
        {
            table->setItem(i, 1, makeItem(reason));
            table->setItem(i, 2, makeItem(now));
            table->setItem(i, 3, makeItem("Active"));
            colorStatus(table);
            return true;
        }
        return false;
    }

    int row = table->rowCount();
    table->insertRow(row);
    table->setItem(row, 0, makeItem(ip));
    table->setItem(row, 1, makeItem(reason));
    table->setItem(row, 2, makeItem(now));
    table->setItem(row, 3, makeItem("Active"));
    colorStatus(table);
    return true;
}
static QString bannedFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/banned_ips.csv";
}
static void saveBanned(QTableWidget *table)
{
    QFile f(bannedFilePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    QTextStream out(&f);
    for (int i = 0; i < table->rowCount(); ++i)
    {
        QString reason = cellText(table, i, 1);
        reason.replace(',', ';');
        out << cellText(table, i, 0) << "," << reason << ","
            << cellText(table, i, 2) << "," << cellText(table, i, 3) << "\n";
    }
}
static void loadBanned(QTableWidget *table)
{
    QFile f(bannedFilePath());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    QTextStream in(&f);
    while (!in.atEnd())
    {
        QStringList p = in.readLine().split(',');
        if (p.size() < 4)
            continue;

        int row = table->rowCount();
        table->insertRow(row);
        for (int c = 0; c < 4; ++c)
            table->setItem(row, c, makeItem(p[c]));
    }
    colorStatus(table);
}

static void refreshActions(GatekeeperView *w, QTableWidget *table)
{
    for (int i = 0; i < table->rowCount(); ++i)
    {
        const QString ip = cellText(table, i, 0);
        const bool active = cellText(table, i, 3) == "Active";

        auto *btn = new QPushButton(active ? "Unban" : "Ban");
        btn->setObjectName(active ? "rowUnbanButton" : "rowBanButton");
        btn->setCursor(Qt::PointingHandCursor);

        QObject::connect(btn, &QPushButton::clicked, w, [w, table, ip, active]()
        {
            for (int r = 0; r < table->rowCount(); ++r)
            {
                if (cellText(table, r, 0) == ip)
                {
                    table->selectRow(r);
                    break;
                }
            }
            if (active)
            {
                QMetaObject::invokeMethod(w, "on_unbanButton_clicked", Qt::QueuedConnection);
            }
            else
            {
                if (addBannedRow(table, ip, "Re-banned"))
                {
                    saveBanned(table);
                    refreshActions(w, table);
                    QMessageBox::information(w, "Banned", "IP " + ip + " has been banned again!");
                }
            }
        });
        auto *holder = new QWidget();
        auto *lay = new QHBoxLayout(holder);
        lay->setContentsMargins(6, 2, 6, 2);
        lay->addWidget(btn);
        table->setCellWidget(i, 4, holder);
    }
}
static const QStringList kMetricNames = {"Total Events", "Alerts", "Brute Force", "Trapdoor Hits", "Unique IPs", "Banned IPs"};
static QList<QLabel *> metricLabels(Ui::GatekeeperView *ui)
{
    return {ui->totalEventsLabel, ui->alertsLabel, ui->bruteForceLabel, ui->trapdoorHitsLabel, ui->uniqueIpsLabel, ui->bannedIpsLabel};
}
static void setupTable(QTableWidget *t)
{
    t->setStyleSheet("QTableWidget { color: #e5e7eb; background-color: #0f1729; gridline-color: #1f2937; } QTableWidget::item { color: #e5e7eb; }");
    t->horizontalHeader()->setHighlightSections(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setVisible(false);
    t->setCornerButtonEnabled(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);

}

static void styleHeader(QTableWidget *t)
{
    QHeaderView *h = t->horizontalHeader();
    h->setVisible(true);
    h->setDefaultAlignment(Qt::AlignCenter);
    h->setSectionResizeMode(QHeaderView::Stretch);
    h->setHighlightSections(false);
    h->setFixedHeight(36);

    QPalette pal = h->palette();
pal.setColor(QPalette::Button, QColor("#16233b"));
    pal.setColor(QPalette::Window, QColor("#16233b"));    h->setPalette(pal);

    for (int c = 0; c < t->columnCount(); ++c)
    {
        if (auto *hi = t->horizontalHeaderItem(c))
        {
hi->setForeground(QColor("#4da3ff"));
            hi->setBackground(QColor("#16233b"));
            QFont f = hi->font();
            f.setBold(true);
            hi->setFont(f);
        }
    }
}
static void buildPageLayouts(Ui::GatekeeperView *ui)
{
    delete ui->gatekeeperPage->layout();
    auto *g = new QGridLayout(ui->gatekeeperPage);
    g->addWidget(ui->logAnalysisBox, 0, 0);
    g->addWidget(ui->detectedBox,    0, 1);
    g->addWidget(ui->previewBox,     1, 0, 1, 2);

    delete ui->bannedPage->layout();
    auto *bv = new QVBoxLayout(ui->bannedPage);
    auto *bh = new QHBoxLayout();

    auto *titleCol = new QVBoxLayout();
    titleCol->addWidget(ui->bannedTitleLabel);
    auto *bannedSub = new QLabel("Manage and review blocked IPs");
    bannedSub->setStyleSheet("color: #8a97ad;");
    titleCol->addWidget(bannedSub);

    bh->addLayout(titleCol);
    bh->addStretch();
    bh->addWidget(ui->addIpButton);
    bv->addLayout(bh);
    ui->bannedTable->hide();
    QTableWidget *newTable = new QTableWidget(0, 5);
    newTable->setObjectName("newBannedTable");
    newTable->setHorizontalHeaderLabels({"IP Address", "Reason", "Added At", "Status", "Actions"});
    bv->addWidget(newTable);
    ui->unbanButton->hide();

    delete ui->reportsPage->layout();

    delete ui->summaryBox->layout();
    auto *sg = new QGridLayout(ui->summaryBox);
    sg->addWidget(ui->totalEventsLabel,  0, 0);
    sg->addWidget(ui->alertsLabel,       0, 1);
    sg->addWidget(ui->bruteForceLabel,   0, 2);
    sg->addWidget(ui->trapdoorHitsLabel, 1, 0);
    sg->addWidget(ui->uniqueIpsLabel,    1, 1);
    sg->addWidget(ui->bannedIpsLabel,    1, 2);
    sg->setSpacing(12);
    for (QLabel *l : metricLabels(ui))
    {
        l->setMinimumHeight(70);
        l->setAlignment(Qt::AlignCenter);
    }

delete ui->exportBox->layout();
    auto *ev = new QVBoxLayout(ui->exportBox);
    ev->addWidget(ui->exportCsvButton);
    ev->addWidget(ui->exportPdfButton);
    ev->addStretch();

    auto *rv = new QVBoxLayout(ui->reportsPage);
    auto *reportsSub = new QLabel("Generate and export security reports");
    reportsSub->setStyleSheet("color: #8a97ad;");

    auto *top = new QHBoxLayout();
    top->addWidget(ui->fromDateEdit);
    top->addWidget(ui->toDateEdit);
    top->addWidget(ui->generateButton);
    top->addStretch();

    auto *mid = new QHBoxLayout();
    mid->addWidget(ui->summaryBox, 3);
    mid->addWidget(ui->exportBox, 1);

    rv->addWidget(ui->reportsTitleLabel);
    rv->addWidget(reportsSub);
    rv->addLayout(top);
    rv->addLayout(mid);
    rv->addStretch();}
static const QString kStyleSheet = R"(
    QMainWindow, QStackedWidget, QWidget#centralwidget, QWidget#gatekeeperPage, QWidget#bannedPage, QWidget#reportsPage { background-color: #0b1220; color: #e6edf7; font-size: 10pt; }
    QGroupBox, QLabel, QLineEdit, QSpinBox, QDateEdit, QPlainTextEdit, QPushButton, QListWidget { color: #e6edf7; font-size: 10pt; }
    QLabel { background: transparent; }
    QTableWidget { color: #e6edf7; font-size: 10pt; }

    QListWidget { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; padding: 6px; outline: 0; }
    QListWidget::item { padding: 10px 12px; border-radius: 6px; }
    QListWidget::item:hover { background-color: #16233b; }
    QListWidget::item:selected { background-color: #7a1f2b; color: white; }

    QGroupBox { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; margin-top: 14px; padding: 12px; font-weight: bold; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #4da3ff; }

    QLineEdit, QSpinBox, QDateEdit, QPlainTextEdit { background-color: #0a1424; border: 1px solid #1c2a44; border-radius: 6px; padding: 6px; }

    QPushButton { background-color: #16233b; border: 1px solid #1c2a44; border-radius: 6px; padding: 8px 14px; }
    QPushButton:hover { background-color: #1d3052; }
    QPushButton:pressed { background-color: #0f1a2e; }

    QPushButton#analyzeButton, QPushButton#generateButton, QPushButton#addIpButton, QPushButton#browseButton { background-color: #1a73e8; border: none; color: white; }
    QPushButton#banButton, QPushButton#unbanButton { background-color: #c62839; border: none; color: white; }
    QPushButton#exportCsvButton { background-color: #1e9e5a; border: none; color: white; }
    QPushButton#exportPdfButton { background-color: #7c4dff; border: none; color: white; }

    QPushButton#analyzeButton:hover, QPushButton#generateButton:hover, QPushButton#addIpButton:hover, QPushButton#browseButton:hover { background-color: #3b8cff; }
    QPushButton#analyzeButton:pressed, QPushButton#generateButton:pressed, QPushButton#addIpButton:pressed, QPushButton#browseButton:pressed { background-color: #1357b5; }
    QPushButton#banButton:hover, QPushButton#unbanButton:hover { background-color: #e03548; }
    QPushButton#banButton:pressed, QPushButton#unbanButton:pressed { background-color: #8f1b29; }
    QPushButton#exportCsvButton:hover { background-color: #27c070; }
    QPushButton#exportCsvButton:pressed { background-color: #157a45; }
    QPushButton#exportPdfButton:hover { background-color: #9370ff; }
    QPushButton#exportPdfButton:pressed { background-color: #5a35c9; }

    QTableWidget { background-color: #0a1424; border: 1px solid #1c2a44; gridline-color: #16233b; selection-background-color: #1a3a66; }
    QPushButton#rowUnbanButton { background-color: #c62839; border: none; color: white; padding: 4px 10px; border-radius: 4px; }
    QPushButton#rowUnbanButton:hover { background-color: #e03548; }
    QPushButton#rowUnbanButton:disabled { background-color: #2a3550; color: #7b88a3; }

    QPushButton#rowBanButton { background-color: #1e9e5a; border: none; color: white; padding: 4px 10px; border-radius: 4px; }
    QPushButton#rowBanButton:hover { background-color: #27c070; }

    QLabel#totalEventsLabel, QLabel#alertsLabel, QLabel#bruteForceLabel, QLabel#trapdoorHitsLabel, QLabel#uniqueIpsLabel, QLabel#bannedIpsLabel
{
        background-color: #16233b; border: 1px solid #1c2a44; border-radius: 8px;
        padding: 12px; font-size: 12pt; font-weight: bold;
    }
)";
GatekeeperView::GatekeeperView(QWidget *parent)    : QMainWindow(parent)
    , ui(new Ui::GatekeeperView)
{
    ui->setupUi(this);

    auto *sidebar = new QListWidget(this);
    sidebar->addItems({"Gatekeeper", "Banned IPs", "Reports"});
    sidebar->setMaximumWidth(180);

    auto *box = qobject_cast<QBoxLayout *>(ui->centralwidget->layout());
    if (!box)
    {
        delete ui->centralwidget->layout();
        box = new QHBoxLayout(ui->centralwidget);
        box->addWidget(ui->pagesStack);
    }
    box->setDirection(QBoxLayout::LeftToRight);
    box->insertWidget(0, sidebar);
    box->setStretchFactor(ui->pagesStack, 1);

    connect(sidebar, &QListWidget::currentRowChanged, ui->pagesStack, &QStackedWidget::setCurrentIndex);
    sidebar->setCurrentRow(0);
        sidebar->hide();

    ui->fromDateEdit->setDate(QDate::currentDate().addDays(-7));
    ui->toDateEdit->setDate(QDate::currentDate());

    ui->bannedTable->clear();
    ui->bannedTable->setRowCount(0);
    ui->bannedTable->setColumnCount(5);
    ui->bannedTable->setHorizontalHeaderLabels({"IP Address", "Reason", "Added At", "Status", "Actions"});

    ui->ipTable->clear();
    ui->ipTable->setRowCount(0);
    ui->ipTable->setColumnCount(3);
    ui->ipTable->setHorizontalHeaderLabels({"IP Address", "Attempts", "Time"});

    setupTable(ui->bannedTable);
    setupTable(ui->ipTable);

    buildPageLayouts(ui);
    loadBanned(ui->bannedTable);

    setStyleSheet(kStyleSheet);
    styleHeader(ui->bannedTable);
    styleHeader(ui->ipTable);
    refreshActions(this, ui->bannedTable);
    ui->bannedTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->bannedTable->setHorizontalHeaderLabels({"IP Address", "Reason", "Added At", "Status", "Actions"});
    for (int c = 0; c < 5; ++c) {
        QTableWidgetItem *h = ui->bannedTable->horizontalHeaderItem(c);
        if (!h) {
            h = new QTableWidgetItem;
            ui->bannedTable->setHorizontalHeaderItem(c, h);
        }
        h->setText(QStringList{"IP Address", "Reason", "Added At", "Status", "Actions"}[c]);
        h->setForeground(QColor("#ffffff"));
        h->setBackground(QColor("#16233b"));
    }
    ui->bannedTable->setHorizontalHeaderLabels({"IP Address", "Reason", "Added At", "Status", "Actions"});
    ui->bannedTable->horizontalHeader()->setVisible(true);
    ui->bannedTable->horizontalHeader()->setMinimumSectionSize(80);
}
void GatekeeperView::showPage(int index)
{
    ui->pagesStack->setCurrentIndex(index);
}
GatekeeperView::~GatekeeperView()
{
    saveBanned(ui->bannedTable);
    delete ui;
}

void GatekeeperView::on_browseButton_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, "Open Log File", "","Log Files (*.log *.txt);;All Files (*.*)");
    if (!filePath.isEmpty())
        ui->logFileName->setText(filePath);
}

void GatekeeperView::on_analyzeButton_clicked()
{
    QString filePath = ui->logFileName->text();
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
    ui->logPreviewEdit->setPlainText(allLines.join('\n'));

    int threshold = ui->failLogSpinBox->value();
    int windowSec = ui->timeSpinBox->value();

    ui->ipTable->setRowCount(0);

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
            int row = ui->ipTable->rowCount();
            ui->ipTable->insertRow(row);
            ui->ipTable->setItem(row, 0, makeItem(it.key()));
            ui->ipTable->setItem(row, 1, makeItem(QString::number(total)));
            ui->ipTable->setItem(row, 2, makeItem(lastAttemptTime[it.key()]));
        }
    }

    QMessageBox::information(this, "Done", "Log analysis complete! Check the table.");
}

void GatekeeperView::on_banButton_clicked()
{
    int row = ui->ipTable->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, "Selection Error", "Please select an IP address from the table first!");
        return;
    }

    QString ip = cellText(ui->ipTable, row, 0);
    if (!addBannedRow(ui->bannedTable, ip, "Brute Force Attack"))
    {
        QMessageBox::warning(this, "Already Banned", "IP " + ip + " is already in the banned list!");
        return;
    }
    saveBanned(ui->bannedTable);
    refreshActions(this, ui->bannedTable);
    QMessageBox::information(this, "Banned", "IP " + ip + " has been added to the banned list!");
}

void GatekeeperView::on_unbanButton_clicked()
{
    int row = ui->bannedTable->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, "Selection Error", "Please select an IP from the banned list first!");
        return;
    }

    QString ip     = cellText(ui->bannedTable, row, 0);
    QString reason = cellText(ui->bannedTable, row, 1);
    QString added  = cellText(ui->bannedTable, row, 2);

    if (cellText(ui->bannedTable, row, 3) == "Inactive")
    {
        QMessageBox::information(this, "Already Unbanned", "IP " + ip + " is already unbanned.");
        return;
    }

    QMessageBox box(this);
    box.setWindowTitle("Unban IP");
    box.setIcon(QMessageBox::Question);
    box.setText("Are you sure you want to unban this IP?");
    box.setInformativeText("IP Address: " + ip + "\nReason: " + reason + "\nBanned At: " + added);
    QPushButton *unbanBtn = box.addButton("Unban", QMessageBox::AcceptRole);
    box.addButton("Cancel", QMessageBox::RejectRole);
    box.exec();

    if (box.clickedButton() != unbanBtn)
        return;

    ui->bannedTable->setItem(row, 3, makeItem("Inactive"));
    colorStatus(ui->bannedTable);
    saveBanned(ui->bannedTable);
    refreshActions(this, ui->bannedTable);
    QMessageBox::information(this, "Unbanned", "IP " + ip + " has been unbanned!");
}

void GatekeeperView::on_addIpButton_clicked()
{
    bool ok;
    QString ip = QInputDialog::getText(this, "Add IP", "Enter IP address:", QLineEdit::Normal, "", &ok).trimmed();
    if (!ok)
        return;
    static const QRegularExpression valid("^((25[0-5]|2[0-4]\\d|1?\\d?\\d)\\.){3}(25[0-5]|2[0-4]\\d|1?\\d?\\d)$");
    if (!valid.match(ip).hasMatch())
    {
        QMessageBox::warning(this, "Invalid IP", "Please enter a valid IPv4 address (e.g. 192.168.1.20).");
        return;
    }
    if (!addBannedRow(ui->bannedTable, ip, "Manually Added"))
    {
        QMessageBox::warning(this, "Already Banned", "IP " + ip + " is already in the banned list!");
        return;
    }
    saveBanned(ui->bannedTable);
    refreshActions(this, ui->bannedTable);
    QMessageBox::information(this, "Banned", "IP " + ip + " has been added to the banned list!");
}

void GatekeeperView::on_generateButton_clicked()
{
    QDate from = ui->fromDateEdit->date();
    QDate to   = ui->toDateEdit->date();
    if (from > to)
    {
        QMessageBox::warning(this, "Invalid Date", "'From' date cannot be after 'To' date.");
        return;
    }
    int totalEvents = 0;
    int bruteForce  = ui->ipTable->rowCount();
    QSet<QString> uniqueIps;

    for (int i = 0; i < ui->ipTable->rowCount(); ++i)
    {
        totalEvents += cellText(ui->ipTable, i, 1).toInt();
        uniqueIps.insert(cellText(ui->ipTable, i, 0));
    }

    int banned = 0;
    for (int i = 0; i < ui->bannedTable->rowCount(); ++i)
    {
        uniqueIps.insert(cellText(ui->bannedTable, i, 0));

        QDate added = QDate::fromString(cellText(ui->bannedTable, i, 2).left(10), "yyyy-MM-dd");
        bool active = cellText(ui->bannedTable, i, 3) == "Active";
        if (active && added >= from && added <= to)
            ++banned;
    }

    ui->totalEventsLabel->setText("Total Events: " + QString::number(totalEvents));
    ui->alertsLabel->setText("Alerts: " + QString::number(bruteForce));
    ui->bruteForceLabel->setText("Brute Force: " + QString::number(bruteForce));
    ui->trapdoorHitsLabel->setText("Trapdoor Hits: 0");
    ui->uniqueIpsLabel->setText("Unique IPs: " + QString::number(uniqueIps.size()));
    ui->bannedIpsLabel->setText("Banned IPs: " + QString::number(banned));

    QMessageBox::information(this, "Report Generated", "Report generated for " + from.toString("yyyy-MM-dd") + " to " + to.toString("yyyy-MM-dd"));
}

void GatekeeperView::on_exportCsvButton_clicked()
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
    out << "From," << ui->fromDateEdit->date().toString("yyyy-MM-dd") << "\n";
    out << "To," << ui->toDateEdit->date().toString("yyyy-MM-dd") << "\n\n";

    out << "Metric,Value\n";
    const QList<QLabel *> labels = metricLabels(ui);
    for (int i = 0; i < labels.size(); ++i)
        out << kMetricNames[i] << "," << labelValue(labels[i]) << "\n";

    out << "\nBanned IP List\n";
    out << "IP Address,Reason,Added At,Status\n";
    for (int i = 0; i < ui->bannedTable->rowCount(); ++i)
    {
        for (int c = 0; c < 4; ++c)
            out << csvEscape(cellText(ui->bannedTable, i, c)) << (c < 3 ? "," : "\n");
    }

    QMessageBox::information(this, "Exported", "Report saved to:\n" + path);
}

void GatekeeperView::on_exportPdfButton_clicked()
{
    QString path = QFileDialog::getSaveFileName(this, "Export PDF", "security_report.pdf", "PDF Files (*.pdf)");
    if (path.isEmpty())
        return;

    QString html = "<h1>Security Report</h1>";
    html += "<p>From: " + ui->fromDateEdit->date().toString("yyyy-MM-dd")  + " &nbsp; To: " + ui->toDateEdit->date().toString("yyyy-MM-dd") + "</p>";

    html += "<h2>Summary</h2><table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    const QList<QLabel *> labels = metricLabels(ui);
    for (int i = 0; i < labels.size(); ++i)
        html += "<tr><td>" + kMetricNames[i] + "</td><td>" + labelValue(labels[i]) + "</td></tr>";
    html += "</table>";

    html += "<h2>Banned IP List</h2><table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    html += "<tr><th>IP Address</th><th>Reason</th><th>Added At</th><th>Status</th></tr>";
    for (int i = 0; i < ui->bannedTable->rowCount(); ++i)
    {
        html += "<tr>";
        for (int c = 0; c < 4; ++c)
            html += "<td>" + cellText(ui->bannedTable, i, c).toHtmlEscaped() + "</td>";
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