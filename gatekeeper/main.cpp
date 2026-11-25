#include <QApplication>
#include <QWidget>
#include <QHBoxLayout>
#include <QListWidget>
#include <QStackedWidget>

#include "gatekeeperpage.h"
#include "bannedpage.h"
#include "reportspage.h"
#include "settingspage.h"

// Sidebar and window color
static const QString kShellStyle = R"(
    QWidget#shell { background-color: #0b1220; }
    QListWidget { background-color: #0f1a2e; border: 1px solid #1c2a44; border-radius: 8px; padding: 6px; outline: 0; color: #e6edf7; font-size: 10pt; }
    QListWidget::item { padding: 10px 12px; border-radius: 6px; }
    QListWidget::item:hover { background-color: #16233b; }
    QListWidget::item:selected { background-color: #7a1f2b; color: white; }
)";

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QWidget window;
    window.setObjectName("shell");
    window.setWindowTitle("Gatekeeper");

    auto *sidebar = new QListWidget;
    sidebar->addItems({"Gatekeeper", "Banned IPs", "Reports", "Settings"});
    sidebar->setMaximumWidth(180);


    auto *gatekeeper = new GatekeeperPage;
    auto *banned     = new BannedPage;
    auto *reports    = new ReportsPage(gatekeeper, banned);
    auto *settings   = new SettingsPage;

    auto *stack = new QStackedWidget;
    stack->addWidget(gatekeeper);
    stack->addWidget(banned);
    stack->addWidget(reports);
    stack->addWidget(settings);


    QObject::connect(gatekeeper, &GatekeeperPage::banRequested,banned, &BannedPage::banIp);

    QObject::connect(sidebar, &QListWidget::currentRowChanged,stack, &QStackedWidget::setCurrentIndex);

    auto *layout = new QHBoxLayout(&window);
    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);

    window.setStyleSheet(kShellStyle);
    sidebar->setCurrentRow(0);
    window.resize(1100, 700);
    window.show();

    return a.exec();
}