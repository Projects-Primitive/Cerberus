#include "trapdoorview.h"
#include <QHostAddress>
#include <QTcpSocket>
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
    } else {
        ui->statusLabel->setText("Status: Failed");
    }
}

void TrapdoorView::onStopClicked()
{
    server->close();
    ui->statusLabel->setText("Status: Stopped");
}

void TrapdoorView::onNewConnection()
{
    QTcpSocket *client = server->nextPendingConnection();

    QString banner = ui->bannerTextEdit->toPlainText();
    client->write(banner.toUtf8());

    client->disconnectFromHost();
}