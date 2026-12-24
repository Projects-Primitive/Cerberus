#include "trapdoorview.h"
#include <QHostAddress>
#include <QTcpSocket>
#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QTableWidgetItem>
#include "ui_trapdoorview.h"
#include <QGridLayout>
#include <QVBoxLayout>
#include <QFile>
#include <QTextStream>
#include <QFileDialog>

TrapdoorView::TrapdoorView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TrapdoorView)
{
    ui->setupUi(this);
    QVBoxLayout *tableLayout = new QVBoxLayout(ui->groupBox_2);
    tableLayout->addWidget(ui->hitsTable);

    QVBoxLayout *logLayout = new QVBoxLayout(ui->groupBox_3);
    logLayout->addWidget(ui->logTextEdit);

    QGridLayout *pageLayout = new QGridLayout(this);
    //position of box
    pageLayout->addWidget(ui->groupBox,   0, 0); //service configaration box
    pageLayout->addWidget(ui->groupBox_2, 0, 1); // recent hits box
    pageLayout->addWidget(ui->groupBox_3, 1, 0, 1, 2); //logs box

    pageLayout->setColumnStretch(0, 1);//box width change bam
    pageLayout->setColumnStretch(1, 2);//box width change dan
    pageLayout->setRowStretch(0, 2);//height change uporer row
    pageLayout->setRowStretch(1, 1);//height change nicher row
    ui->groupBox->setMinimumWidth(430);//er theke weidth theke soto hobe na

    //export log button
    QPushButton *exportButton = new QPushButton("Export Log");
    exportButton->setStyleSheet("background-color: #2563eb; color: white;");
    tableLayout->addWidget(exportButton);
    connect(exportButton, &QPushButton::clicked, this, &TrapdoorView::onExportClicked);

    //clear hits
    QPushButton *clearButton = new QPushButton("Clear Hits");
    clearButton->setStyleSheet("background-color: #475569; color: white;");
    tableLayout->addWidget(clearButton);
    connect(clearButton, &QPushButton::clicked, this, &TrapdoorView::onClearClicked);

    ui->logTextEdit->document()->setMaximumBlockCount(100);//logs box e maximum koita line thakte pare

    //=====new TCP server toiri kore========
    server = new QTcpServer(this);
    connect(server, &QTcpServer::newConnection, this, &TrapdoorView::onNewConnection);

    connect(ui->startButton, &QPushButton::clicked, this, &TrapdoorView::onStartClicked);
    connect(ui->stopButton, &QPushButton::clicked, this, &TrapdoorView::onStopClicked);
    ui->hitsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    setupDatabase();//make data base
    loadHits();//purono hit dekhao

    ui->statusLabel->setText("Status: Stopped");
    ui->statusLabel->setStyleSheet("color: #ff4d4d; font-weight: bold;");

    setStyleSheet(
        "QWidget { background-color: #0a0f1c; color: #e5e7eb; }" //background
        "QGroupBox { background-color: #0f1729; border: 1px solid #1f2937; border-radius: 10px; margin-top: 12px; padding-top: 14px; }" //box gula
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px; color: #9ca3af; }" //uporer box er title
        "QSpinBox, QComboBox, QTextEdit, QPlainTextEdit { border: 1px solid #1f2937; border-radius: 6px; background-color: #0f1729; padding: 4px; }"
        "QTableWidget { border: 1px solid #1f2937; border-radius: 10px; background-color: #0f1729; gridline-color: #1f2937; }"
        "QHeaderView::section { background-color: #0f1729; color: #9ca3af; border: none; border-bottom: 1px solid #1f2937; padding: 6px; }"
        "QPushButton { border-radius: 6px; padding: 8px 14px; font-weight: bold; }"
        "QPushButton#startButton { background-color: #1e9e4a; }" //start button colour
        "QPushButton#stopButton { background-color: #d63031; }"//stop button colour
        );
}

//destructor data muse fele delete korle
TrapdoorView::~TrapdoorView()
{
    delete ui;
}

//start
void TrapdoorView::onStartClicked()
{
    if (server->isListening()) {
        return;
    }
    quint16 port = ui->portSpinBox->value();

    if (server->listen(QHostAddress::Any, port)) {
        ui->statusLabel->setText("Status: Running");//running status
        ui->statusLabel->setStyleSheet("color: #2ecc71; font-weight: bold;");
    } else {
        ui->statusLabel->setText("Status: Failed");
    }
}

void TrapdoorView::onClearClicked()
{
    ui->hitsTable->setRowCount(0);
    ui->logTextEdit->clear();

    QSqlQuery q;
    q.exec("DELETE FROM trapdoor_hits");
}

void TrapdoorView::onExportClicked()
{
    QString path = QFileDialog::getSaveFileName(this, "Export Trapdoor Log",
                                                "trapdoor_log.txt", "Log Files (*.log *.txt)");
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    QTextStream out(&file);
    QSqlQuery q("SELECT ip, port, time FROM trapdoor_hits ORDER BY id");
    while (q.next()) {
        QString ip = q.value(0).toString();
        if (ip.startsWith("::ffff:"))
            ip = ip.mid(7);

        QDateTime dt = QDateTime::fromString(q.value(2).toString(), "yyyy-MM-dd hh:mm:ss");
        QString stamp = QLocale::c().toString(dt, "MMM d hh:mm:ss");

        out << stamp << " trapdoor sshd: Failed password for root from "
            << ip << " port " << q.value(1).toString() << "\n";
    }
    ui->logTextEdit->appendPlainText("Log exported: " + path);
}

//stop
void TrapdoorView::onStopClicked()
{
    server->close();
    ui->statusLabel->setText("Status: Stopped");//stop status colour
    ui->statusLabel->setStyleSheet("color: #ff4d4d; font-weight: bold;");
}

void TrapdoorView::onNewConnection()
{
    //attacker er info neo
    QTcpSocket *client = server->nextPendingConnection();
    QString ip = client->peerAddress().toString();
    if (ip.startsWith("::ffff:")) ip = ip.mid(7);
    quint16 clientPort = client->peerPort();
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

    client->waitForReadyRead(1000);//1000millisec=1s wait max for info
    QString firstData = QString::fromUtf8(client->readAll()).trimmed();
    QString banner = ui->bannerTextEdit->toPlainText();
    QByteArray body = banner.toUtf8();
    QByteArray resp = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: "
                      + QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
    client->write(resp);
    if (firstData.startsWith("GET /favicon.ico")) {
        client->disconnectFromHost();
        return;
    }
    QDateTime now = QDateTime::currentDateTime();
    if (lastHit.contains(ip) && lastHit[ip].secsTo(now) < 5) {
        client->disconnectFromHost();
        return;
    }

    lastHit[ip] = now;
    int row = ui->hitsTable->rowCount();
    ui->hitsTable->insertRow(row);
    ui->hitsTable->setItem(row, 0, new QTableWidgetItem(ip));
    ui->hitsTable->setItem(row, 1, new QTableWidgetItem(QString::number(clientPort)));
    ui->hitsTable->setItem(row, 2, new QTableWidgetItem(time));
    ui->logTextEdit->appendPlainText("[" + time + "] Trapdoor Hit from " + ip + ":" + QString::number(clientPort));
    ui->logTextEdit->appendPlainText("    First data: " + firstData);

    //database e info save
    QSqlQuery q;
    q.prepare("INSERT INTO trapdoor_hits (ip, port, time, first_data) "
              "VALUES (?, ?, ?, ?)");
    q.addBindValue(ip);
    q.addBindValue(clientPort);
    q.addBindValue(time);
    q.addBindValue(firstData);
    q.exec();

    //alerts page e dekhono info gula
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

//loadhits app bondho hole jeno sob kisu harai na jai seita ensure kore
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