#include "settingspage.h"

#include <QLabel>
#include <QGroupBox>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QPainter>
#include <QStyleOptionButton>
#include "../login/changecredentialsdialog.h"
#include <QPushButton>

//  On/Off Toggle Switch widget
class ToggleSwitch : public QCheckBox
{
public:
    explicit ToggleSwitch(QWidget *parent = nullptr) : QCheckBox(parent)
    {
        setFixedSize(44, 24);
        setCursor(Qt::PointingHandCursor);
    }

protected:

    bool hitButton(const QPoint &pos) const override
    {
        return rect().contains(pos);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        // Track (Background)
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? QColor(0x2ecc71) : QColor(0x2a3954));
        p.drawRoundedRect(0, 2, 42, 20, 10, 10);

        // Thumb (Circle)
        p.setBrush(Qt::white);
        int x = isChecked() ? 23 : 3;
        p.drawEllipse(x, 4, 16, 16);
    }
};

//  SETTINGS PAGE  COLOR
static const QString kSettingsStyle = R"(
    QWidget#settingsPage { background-color: #0b1220; }

    QGroupBox, QLabel, QLineEdit, QSpinBox, QComboBox, QPushButton { color: #e6edf7; font-size: 10pt; }
    QLabel { background: transparent; }

    QLabel#settingsTitleLabel { color: #e6edf7; font-size: 18pt; font-weight: bold; }
    QLabel#settingsSubLabel   { color: #8a97ad; }
    QLabel#fieldLabel         { color: #8a97ad; font-size: 9pt; }

    QGroupBox { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; margin-top: 14px; padding: 14px; font-weight: bold; }
    QGroupBox { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; margin-top: 14px; padding: 14px; font-weight: bold; }
    QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #4da3ff; }

    QLineEdit, QSpinBox, QComboBox
    {
        background-color: #0a1424;
        border: 1px solid #1c2a44;
        border-radius: 6px;
        padding: 7px 10px;
    }
    QComboBox::drop-down { border: none; width: 24px; }
    QComboBox QAbstractItemView { background-color: #0f1a2e; color: #e6edf7; selection-background-color: #1a3a66; }

    QPushButton#browseDbButton { background-color: #1a73e8; border: none; border-radius: 6px; padding: 7px 14px; color: white; }
    QPushButton#browseDbButton:hover { background-color: #3b8cff; }
    QPushButton#browseDbButton:pressed { background-color: #1357b5; }

    QPushButton#saveSettingsButton { background-color: #1a73e8; border: none; border-radius: 6px; padding: 8px 18px; color: white; font-weight: bold; }
    QPushButton#saveSettingsButton:hover { background-color: #3b8cff; }
    QPushButton#saveSettingsButton:pressed { background-color: #1357b5; }
)";

static QWidget *makeToggleRow(const QString &text, QCheckBox *toggle)
{
    auto *w = new QWidget;
    w->setStyleSheet("background-color: #0a1424; border: 1px solid #1c2a44; border-radius: 6px;");
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(12, 8, 12, 8);
    auto *lbl = new QLabel(text);
    lbl->setStyleSheet("border: none;");
    h->addWidget(lbl);
    h->addStretch();
    h->addWidget(toggle);
    return w;
}

SettingsPage::SettingsPage(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("settingsPage");
    setAttribute(Qt::WA_StyledBackground, true);

    // Title
    auto *title = new QLabel("Settings");
    title->setObjectName("settingsTitleLabel");
    auto *sub = new QLabel("Configure application preferences");
    sub->setObjectName("settingsSubLabel");

    // Network Settings
    auto *netBox = new QGroupBox("Network Settings");
    auto *netLbl1 = new QLabel("Network Interface");
    netLbl1->setObjectName("fieldLabel");
    networkInterfaceCombo = new QComboBox;
    networkInterfaceCombo->addItems({"Wi-Fi (192.168.1.15)", "Ethernet (192.168.1.10)", "Loopback (127.0.0.1)"});

    auto *netLbl2 = new QLabel("Scan Interval (seconds)");
    netLbl2->setObjectName("fieldLabel");
    scanIntervalSpin = new QSpinBox;
    scanIntervalSpin->setRange(1, 3600);
    scanIntervalSpin->setValue(5);

    auto *nv = new QVBoxLayout(netBox);
    nv->addWidget(netLbl1);
    nv->addWidget(networkInterfaceCombo);
    nv->addSpacing(6);
    nv->addWidget(netLbl2);
    nv->addWidget(scanIntervalSpin);
    nv->addStretch();

    // Security Settings
    auto *secBox = new QGroupBox("Security Settings");
    auto *secLbl1 = new QLabel("Brute Force Threshold");
    secLbl1->setObjectName("fieldLabel");
    bruteForceThresholdSpin = new QSpinBox;
    bruteForceThresholdSpin->setRange(1, 1000);
    bruteForceThresholdSpin->setValue(5);

    auto *secLbl2 = new QLabel("Time Window (seconds)");
    secLbl2->setObjectName("fieldLabel");
    timeWindowSpin = new QSpinBox;
    timeWindowSpin->setRange(1, 86400);
    timeWindowSpin->setValue(60);

    auto *sv = new QVBoxLayout(secBox);
    sv->addWidget(secLbl1);
    sv->addWidget(bruteForceThresholdSpin);
    sv->addSpacing(6);
    sv->addWidget(secLbl2);
    sv->addWidget(timeWindowSpin);
    sv->addStretch();

    // Alert Settings
    auto *alertBox = new QGroupBox("Alert Settings");
    soundAlertsToggle   = new ToggleSwitch;
    emailAlertsToggle   = new ToggleSwitch;
    notificationsToggle = new ToggleSwitch;

    soundAlertsToggle->setChecked(true);
    emailAlertsToggle->setChecked(false);
    notificationsToggle->setChecked(true);

    auto *av = new QVBoxLayout(alertBox);
    av->setSpacing(10);
    av->addWidget(makeToggleRow("Enable Sound Alerts", soundAlertsToggle));
    av->addWidget(makeToggleRow("Enable Email Alerts", emailAlertsToggle));
    av->addWidget(makeToggleRow("Show Notifications", notificationsToggle));
    av->addStretch();

    //  Database
    auto *dbBox = new QGroupBox("Database");
    auto *dbLbl = new QLabel("Database Location");
    dbLbl->setObjectName("fieldLabel");

    dbLocationEdit = new QLineEdit("data/cerberus.db");
    auto *browseBtn = new QPushButton("Browse");
    browseBtn->setObjectName("browseDbButton");

    auto *dbRow = new QHBoxLayout;
    dbRow->addWidget(dbLocationEdit);
    dbRow->addWidget(browseBtn);

    auto *saveBtn = new QPushButton("Save Settings");
    saveBtn->setObjectName("saveSettingsButton");

    auto *saveRow = new QHBoxLayout;
    saveRow->addStretch();
    auto *changeLoginBtn = new QPushButton("Change Login");
    saveRow->addWidget(changeLoginBtn);
    saveRow->addWidget(saveBtn);

    auto *dv = new QVBoxLayout(dbBox);
    dv->addWidget(dbLbl);
    dv->addLayout(dbRow);
    dv->addStretch();
    dv->addLayout(saveRow);

    auto *grid = new QGridLayout;
    grid->setSpacing(14);
    grid->addWidget(netBox,   0, 0);
    grid->addWidget(alertBox, 0, 1);
    grid->addWidget(secBox,   1, 0);
    grid->addWidget(dbBox,    1, 1);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(title);
    mainLayout->addWidget(sub);
    mainLayout->addLayout(grid, 1);

    setStyleSheet(kSettingsStyle);
    connect(changeLoginBtn, &QPushButton::clicked, this, &SettingsPage::onChangeLogin);

    QSettings settings("CerberusTeam", "SecurityMonitor");
    networkInterfaceCombo->setCurrentIndex(settings.value("networkInterface", 0).toInt());
    scanIntervalSpin->setValue(settings.value("scanInterval", 5).toInt());
    bruteForceThresholdSpin->setValue(settings.value("bruteForceThreshold", 5).toInt());
    timeWindowSpin->setValue(settings.value("timeWindow", 60).toInt());
    soundAlertsToggle->setChecked(settings.value("soundAlerts", true).toBool());
    emailAlertsToggle->setChecked(settings.value("emailAlerts", false).toBool());
    notificationsToggle->setChecked(settings.value("notifications", true).toBool());
    dbLocationEdit->setText(settings.value("dbLocation", "data/cerberus.db").toString());

    connect(browseBtn, &QPushButton::clicked, this, &SettingsPage::onBrowseDatabase);
    connect(saveBtn,   &QPushButton::clicked, this, &SettingsPage::onSaveSettings);
}

int SettingsPage::bruteForceThreshold() const
{
    return bruteForceThresholdSpin->value();
}

int SettingsPage::timeWindowSeconds() const
{
    return timeWindowSpin->value();
}

void SettingsPage::onBrowseDatabase()
{
    QString path = QFileDialog::getSaveFileName(this, "Select Database File", dbLocationEdit->text(), "SQLite Database (*.db);;All Files (*.*)");
    if (!path.isEmpty())
        dbLocationEdit->setText(path);
}
void SettingsPage::onChangeLogin()
{
    ChangeCredentialsDialog dlg(this);
    dlg.exec();
}

void SettingsPage::onSaveSettings()
{
    QSettings settings("CerberusTeam", "SecurityMonitor");
    settings.setValue("networkInterface", networkInterfaceCombo->currentIndex());
    settings.setValue("scanInterval", scanIntervalSpin->value());
    settings.setValue("bruteForceThreshold", bruteForceThresholdSpin->value());
    settings.setValue("timeWindow", timeWindowSpin->value());
    settings.setValue("soundAlerts", soundAlertsToggle->isChecked());
    settings.setValue("emailAlerts", emailAlertsToggle->isChecked());
    settings.setValue("notifications", notificationsToggle->isChecked());
    settings.setValue("dbLocation", dbLocationEdit->text());

    QMessageBox::information(this, "Settings Saved", "Application preferences have been saved!");
}