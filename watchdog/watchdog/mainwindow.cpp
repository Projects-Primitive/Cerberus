#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "devicesview.h"
#include "../../trapdoor/trapdoorview.h"
#include "../../gatekeeper/gatekeeperview.h"
#include "../../dashboard/dashboardview.h"
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QStringList>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("CERBERUS - The Three-Headed Guardian");
    resize(1100, 650);

    m_db.open("cerberus.db");
    m_db.createTables();
    m_db.addVendor("C8E7D8", "My Router (test)");
        m_db.addVendor("D019D3", "Itel Mobile");

    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    QWidget *sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(200);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);

    QLabel *logo = new QLabel("CERBERUS");
    logo->setObjectName("logo");
    logo->setAlignment(Qt::AlignCenter);
    sideLayout->addWidget(logo);

    QStackedWidget *pages = new QStackedWidget;
    GatekeeperView *gatekeeperView = nullptr;

    QStringList names = {"Dashboard", "Devices", "Alerts", "Trapdoor",
                         "Gatekeeper", "Banned IPs", "Reports", "Settings"};

    for (int i = 0; i < names.size(); i++) {
        QPushButton *button = new QPushButton(names[i]);
        button->setObjectName("menuButton");
        button->setCheckable(true);
        button->setAutoExclusive(true);
        sideLayout->addWidget(button);

        QWidget *page;
        if (names[i] == "Dashboard") {
            page = new DashboardView(this);
        } else if (names[i] == "Devices") {
            page = new DevicesView(&m_db);
        } else if (names[i] == "Trapdoor") {
            page = new TrapdoorView(this);
        } else if (names[i] == "Gatekeeper") {
            gatekeeperView = new GatekeeperView(this);
            page = gatekeeperView;
        } else if (names[i] == "Banned IPs" || names[i] == "Reports") {
            page = new QWidget;
        } else {
            QLabel *label = new QLabel(names[i] + " page (coming soon)");
            label->setAlignment(Qt::AlignCenter);
            page = label;
        }
        pages->addWidget(page);


        QString name = names[i];
       connect(button, &QPushButton::clicked, this, [pages, i, name, gatekeeperView, names]() {
            if (name == "Banned IPs" && gatekeeperView) {
                pages->setCurrentIndex(names.indexOf("Gatekeeper"));
                gatekeeperView->showPage(1);
            } else if (name == "Reports" && gatekeeperView) {
                pages->setCurrentIndex(names.indexOf("Gatekeeper"));
                gatekeeperView->showPage(2);
            } else {
                pages->setCurrentIndex(i);
                if (name == "Gatekeeper" && gatekeeperView)
                    gatekeeperView->showPage(0);
            }
        });


        if (names[i] == "Dashboard") {
            button->setChecked(true);
            pages->setCurrentIndex(i);
        }
    }
    sideLayout->addStretch();

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(pages);
    setCentralWidget(central);

    setStyleSheet(
        "QMainWindow, QWidget { background-color: #0b1220; color: #e5e7eb; }"
        "#sidebar { background-color: #090e1a; border-right: 1px solid #1f2937; }"
        "#logo { font-size: 22px; font-weight: bold; color: #ef4444; padding: 20px 0; }"
        "#menuButton { text-align: left; padding: 12px 16px; border: none;"
        "              font-size: 14px; background: transparent; }"
        "#menuButton:hover { background-color: #161d2e; }"
        "#menuButton:checked { background-color: #7f1d1d; color: white; }"
        "#pageTitle { font-size: 24px; font-weight: bold; }"
        "#pageSubtitle { color: #9ca3af; }"
        "#scanButton { background-color: #2563eb; color: white; padding: 8px 18px;"
        "              border: none; border-radius: 4px; }"
        "#scanButton:hover { background-color: #1d4ed8; }"
        "QTableWidget { background-color: #0f1729; gridline-color: #1f2937;"
        "               border: 1px solid #1f2937; }"
        "QHeaderView::section { background-color: #0f1729; color: #9ca3af;"
        "                       padding: 6px; border: none; }"
        "QTableWidget::item:selected { background-color: #1e3a8a; }"
        "QLineEdit { background-color: #0f1729; border: 1px solid #1f2937;"
        "            border-radius: 4px; padding: 6px; }"
        "#pageButton { background-color: #0f1729; border: 1px solid #1f2937;"
        "              border-radius: 4px; padding: 6px 12px; }"
        "#pageButton:disabled { color: #4b5563; }"
        "#panel { background-color: #0f1729; border: 1px solid #1f2937;"
        "         border-radius: 6px; }"
        "#panel QLabel { background: transparent; }"
        "#panelTitle { font-size: 16px; font-weight: bold; }"
        "#detailName { color: #9ca3af; }"
        "#trustButton { background-color: #2563eb; color: white; padding: 10px;"
        "               border: none; border-radius: 4px; }"
        "#trustButton:hover { background-color: #1d4ed8; }"
        "#blockButton { background-color: #b91c1c; color: white; padding: 10px;"
        "               border: none; border-radius: 4px; }"
        "#blockButton:hover { background-color: #991b1b; }"
        "#trustButton:disabled, #blockButton:disabled { background-color: #1f2937; color: #6b7280; }"
        );
}

MainWindow::~MainWindow()
{
    delete ui;
}