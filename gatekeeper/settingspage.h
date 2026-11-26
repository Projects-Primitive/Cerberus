#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QWidget>

class QComboBox;
class QSpinBox;
class QCheckBox;
class QLineEdit;

// Settings page: Network, Security, Alert ebong Database settings manage kore
class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

    // Gatekeeper page theke default value nite chaile
    int bruteForceThreshold() const;
    int timeWindowSeconds() const;

private slots:
    void onBrowseDatabase();
    void onSaveSettings();
    void onChangeLogin();

private:
    QComboBox *networkInterfaceCombo;
    QSpinBox  *scanIntervalSpin;
    QSpinBox  *bruteForceThresholdSpin;
    QSpinBox  *timeWindowSpin;

    QCheckBox *soundAlertsToggle;
    QCheckBox *emailAlertsToggle;
    QCheckBox *notificationsToggle;

    QLineEdit *dbLocationEdit;
};

#endif // SETTINGSPAGE_H