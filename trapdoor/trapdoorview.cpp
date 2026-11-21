#include "trapdoorview.h"
#include <QHostAddress>
#include <QTcpSocket>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTableWidgetItem>
#include "ui_trapdoorview.h"

TrapdoorView::TrapdoorView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TrapdoorView)
{
    ui->setupUi(this);
    server = new QTcpServer(this);
    connect(server, &QTcpServer::newConnection, this, &TrapdoorView::onNewConnection);

    connect(ui->startButton, &QPushButton::clicked, this, &TrapdoorView::onStartClicked);
    connect(ui->stopButton, &QPushButton::clicked, this, &TrapdoorView::onStopClicked);
    ui->hitsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    setupDatabase();
    loadHits();
    ui->statusLabel->setText("Status: Stopped");
    ui->statusLabel->setStyleSheet("color: #ff4d4d; font-weight: bold;");
    setStyleSheet(
        "QWidget { background-color: #0b1220; color: #e6e6e6; }"
        "QGroupBox { border: 1px solid white; margin-top: 10px; padding-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 4px; }"
        "QSpinBox, QComboBox, QTextEdit, QPlainTextEdit { border: 1px solid white; background-color: #0d1626; }"
        "QTableWidget { border: 1px solid white; background-color: #0d1626; gridline-color: #8a94a6; }"
        "QHeaderView::section { background-color: #16213a; border: 1px solid #8a94a6; padding: 4px; }"
        "QPushButton { border-radius: 4px; padding: 6px; }"
        "QPushButton#startButton { background-color: #1e9e4a; }"
        "QPushButton#stopButton { background-color: #d63031; }"
        );
}

TrapdoorView::~TrapdoorView()
{
    delete ui;
}
void TrapdoorView::onStartClicked()
{
    if (server->isListening()) {
        return;
    }
    quint16 port = ui->portSpinBox->value();

    if (server->listen(QHostAddress::Any, port)) {
        ui->statusLabel->setText("Status: Running");
        ui->statusLabel->setStyleSheet("color: #2ecc71; font-weight: bold;");
    } else {
        ui->statusLabel->setText("Status: Failed");
    }
}

void TrapdoorView::onStopClicked()
{
    server->close();
    ui->statusLabel->setText("Status: Stopped");
    ui->statusLabel->setStyleSheet("color: #ff4d4d; font-weight: bold;");
}

void TrapdoorView::onNewConnection()
{
    QTcpSocket *client = server->nextPendingConnection();
    QString ip = client->peerAddress().toString();
    quint16 clientPort = client->peerPort();
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    int row = ui->hitsTable->rowCount();
    ui->hitsTable->insertRow(row);
    ui->hitsTable->setItem(row, 0, new QTableWidgetItem(ip));
    ui->hitsTable->setItem(row, 1, new QTableWidgetItem(QString::number(clientPort)));
    ui->hitsTable->setItem(row, 2, new QTableWidgetItem(time));
    client->waitForReadyRead(1000);
    QString firstData = QString::fromUtf8(client->readAll()).trimmed();
    QString banner = ui->bannerTextEdit->toPlainText();
    client->write(banner.toUtf8());
    ui->logTextEdit->appendPlainText("[" + time + "] Trapdoor Hit from " + ip + ":" + QString::number(clientPort));
    ui->logTextEdit->appendPlainText("    First data: " + firstData);
    QSqlQuery q;
    q.prepare("INSERT INTO trapdoor_hits (ip, port, time, first_data) "
              "VALUES (?, ?, ?, ?)");
    q.addBindValue(ip);
    q.addBindValue(clientPort);
    q.addBindValue(time);
    q.addBindValue(firstData);
    q.exec();
    QSqlQuery a;
    a.prepare("INSERT INTO alerts (type, severity, message, timestamp) "
              "VALUES (?, ?, ?, ?)");
    a.addBindValue("Trapdoor Hit");
    a.addBindValue("Medium");
    a.addBindValue("Hit from " + ip + " on port " + QString::number(clientPort));
    a.addBindValue(time);
    if (!a.exec()) {
        ui->logTextEdit->appendPlainText("Alert save failed: " + a.lastError().text());
    }
    client->disconnectFromHost();
}
void TrapdoorView::setupDatabase()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("cerberus.db");

    if (!db.open()) {

        ui->logTextEdit->appendPlainText("DB error: " + db.lastError().text());
        return;
    }
    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS trapdoor_hits ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "ip TEXT, port INTEGER, time TEXT, first_data TEXT)");
    query.exec("CREATE TABLE IF NOT EXISTS alerts ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "type TEXT, message TEXT, severity TEXT, timestamp TEXT, acknowledged INTEGER DEFAULT 0)");
    ui->logTextEdit->appendPlainText("Database connected");
}

void TrapdoorView::loadHits()
{
    QSqlQuery query("SELECT ip, port, time FROM trapdoor_hits ORDER BY id");
    while (query.next()) {
        int row = ui->hitsTable->rowCount();
        ui->hitsTable->insertRow(row);
        ui->hitsTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString()));
        ui->hitsTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        ui->hitsTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
    }
}