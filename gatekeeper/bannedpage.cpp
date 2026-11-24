#include "bannedpage.h"
#include "pagehelpers.h"

#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QRegularExpression>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QColor>

// =====================================================================
//  BANNED PAGE-ER SHOB COLOR EKHANE CHANGE KORUN
// =====================================================================
static const QString kBannedStyle = R"(
    QWidget#bannedPage { background-color: #0b1220; }

    QLabel, QLineEdit, QPushButton { color: #e6edf7; font-size: 10pt; }
    QLabel { background: transparent; }

    QLabel#bannedTitleLabel { color: #e6edf7; font-size: 18pt; font-weight: bold; }
    QLabel#bannedSubLabel   { color: #8a97ad; }

    QPushButton { background-color: #16233b; border: 1px solid #1c2a44; border-radius: 6px; padding: 8px 14px; }

    QPushButton#addIpButton { background-color: #1a73e8; border: none; color: white; }
    QPushButton#addIpButton:hover { background-color: #3b8cff; }
    QPushButton#addIpButton:pressed { background-color: #1357b5; }

    QTableWidget { color: #e6edf7; font-size: 10pt; background-color: #0a1424; border: 1px solid #1c2a44; gridline-color: #16233b; selection-background-color: #1a3a66; }

    QPushButton#rowUnbanButton { background-color: #c62839; border: none; color: white; padding: 4px 10px; border-radius: 4px; }
    QPushButton#rowUnbanButton:hover { background-color: #e03548; }
    QPushButton#rowUnbanButton:disabled { background-color: #2a3550; color: #7b88a3; }

    QPushButton#rowBanButton { background-color: #1e9e5a; border: none; color: white; padding: 4px 10px; border-radius: 4px; }
    QPushButton#rowBanButton:hover { background-color: #27c070; }
)";

BannedPage::BannedPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("bannedPage");
    setAttribute(Qt::WA_StyledBackground, true);

    // ---------- Title ----------
    auto *title = new QLabel("Banned IPs");
    title->setObjectName("bannedTitleLabel");
    auto *sub = new QLabel("Manage and review blocked IPs");
    sub->setObjectName("bannedSubLabel");

    auto *addIpButton = new QPushButton("Add IP");
    addIpButton->setObjectName("addIpButton");

    // ---------- Table ----------
    table = new QTableWidget;
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"IP Address", "Reason", "Added At", "Status", "Actions"});
    setupTable(table);

    // ---------- Layout ----------
    auto *titleCol = new QVBoxLayout;
    titleCol->addWidget(title);
    titleCol->addWidget(sub);

    auto *top = new QHBoxLayout;
    top->addLayout(titleCol);
    top->addStretch();
    top->addWidget(addIpButton);

    auto *v = new QVBoxLayout(this);
    v->addLayout(top);
    v->addWidget(table);

    // ---------- Style + data ----------
    setStyleSheet(kBannedStyle);
    load();
    styleHeader(table);
    refreshActions();
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Fixed);
    table->setColumnWidth(4, 110);

    connect(addIpButton, &QPushButton::clicked, this, &BannedPage::onAddIp);
}

BannedPage::~BannedPage()
{
    save();
}

// ---------------------------------------------------------------------
//  Reports page-er jonno data
// ---------------------------------------------------------------------
QStringList BannedPage::allIps() const
{
    QStringList ips;
    for (int i = 0; i < table->rowCount(); ++i)
        ips << cellText(table, i, 0);
    return ips;
}

int BannedPage::activeBannedBetween(const QDate &from, const QDate &to) const
{
    int count = 0;
    for (int i = 0; i < table->rowCount(); ++i)
    {
        QDate added = QDate::fromString(cellText(table, i, 2).left(10), "yyyy-MM-dd");
        bool active = cellText(table, i, 3) == "Active";
        if (active && added >= from && added <= to)
            ++count;
    }
    return count;
}

QList<QStringList> BannedPage::rows() const
{
    QList<QStringList> result;
    for (int i = 0; i < table->rowCount(); ++i)
    {
        QStringList r;
        for (int c = 0; c < 4; ++c)
            r << cellText(table, i, c);
        result << r;
    }
    return result;
}

// ---------------------------------------------------------------------
//  Ban / Unban / Add
// ---------------------------------------------------------------------
void BannedPage::banIp(const QString &ip, const QString &reason)
{
    if (!addRow(ip, reason))
    {
        QMessageBox::warning(this, "Already Banned", "IP " + ip + " is already in the banned list!");
        return;
    }
    save();
    refreshActions();
    QMessageBox::information(this, "Banned", "IP " + ip + " has been added to the banned list!");
}

void BannedPage::onAddIp()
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
    banIp(ip, "Manually Added");
}

void BannedPage::unbanSelected()
{
    int row = table->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, "Selection Error", "Please select an IP from the banned list first!");
        return;
    }

    QString ip     = cellText(table, row, 0);
    QString reason = cellText(table, row, 1);
    QString added  = cellText(table, row, 2);

    if (cellText(table, row, 3) == "Inactive")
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

    table->setItem(row, 3, makeItem("Inactive"));
    colorStatus();
    save();
    refreshActions();
    QMessageBox::information(this, "Unbanned", "IP " + ip + " has been unbanned!");
}

// ---------------------------------------------------------------------
//  Table helper
// ---------------------------------------------------------------------
bool BannedPage::addRow(const QString &ip, const QString &reason)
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
            colorStatus();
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
    colorStatus();
    return true;
}

// Status column-er color (Active = sobuj, Inactive = lal)
void BannedPage::colorStatus()
{
    for (int i = 0; i < table->rowCount(); ++i)
    {
        QTableWidgetItem *it = table->item(i, 3);
        if (!it)
            continue;
        bool active = (it->text() == "Active");
        it->setForeground(active ? QColor(0x2ecc71) : QColor(0xff5c6c));
        it->setBackground(active ? QColor(0x12382a) : QColor(0x3d1a22));
        it->setTextAlignment(Qt::AlignCenter);
    }
}

void BannedPage::refreshActions()
{
    for (int i = 0; i < table->rowCount(); ++i)
    {
        const QString ip = cellText(table, i, 0);
        const bool active = cellText(table, i, 3) == "Active";

        auto *btn = new QPushButton(active ? "Unban" : "Ban");
        btn->setObjectName(active ? "rowUnbanButton" : "rowBanButton");
        btn->setCursor(Qt::PointingHandCursor);

        connect(btn, &QPushButton::clicked, this, [this, ip, active]()
        {
            for (int r = 0; r < table->rowCount(); ++r)
            {
                if (cellText(table, r, 0) == ip)
                {
                    table->setCurrentCell(r, 0);
                    break;
                }
            }
            if (active)
            {
                QTimer::singleShot(0, this, [this]() { unbanSelected(); });
            }
            else if (addRow(ip, "Re-banned"))
            {
                save();
                refreshActions();
                QMessageBox::information(this, "Banned", "IP " + ip + " has been banned again!");
            }
        });

        auto *holder = new QWidget();
        auto *lay = new QHBoxLayout(holder);
        lay->setContentsMargins(6, 2, 6, 2);
        lay->addWidget(btn);
        table->setCellWidget(i, 4, holder);
    }
}

// ---------------------------------------------------------------------
//  File-e save / load
// ---------------------------------------------------------------------
QString BannedPage::filePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return dir + "/banned_ips.csv";
}

void BannedPage::save()
{
    QFile f(filePath());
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

void BannedPage::load()
{
    QFile f(filePath());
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
    colorStatus();
}
