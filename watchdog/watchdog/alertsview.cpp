#include "alertsview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>

AlertsView::AlertsView(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Security Alerts");
    title->setObjectName("pageTitle");
    QLabel *subtitle = new QLabel("View all security alerts and events");
    subtitle->setObjectName("pageSubtitle");

    m_ackButton = new QPushButton("Acknowledge");
    m_ackButton->setObjectName("scanButton");
    m_ackButton->setEnabled(false);

    QVBoxLayout *titles = new QVBoxLayout;
    titles->addWidget(title);
    titles->addWidget(subtitle);

    QHBoxLayout *top = new QHBoxLayout;
    top->addLayout(titles);
    top->addStretch();
    top->addWidget(m_ackButton);
    layout->addLayout(top);

    m_table = new QTableWidget;
    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels({"Time", "Type", "Message", "Severity", "Status"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table, 1);

    connect(m_ackButton, &QPushButton::clicked, this, &AlertsView::acknowledgeSelected);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        m_ackButton->setEnabled(!m_table->selectedRanges().isEmpty());
    });

    loadAlerts();
}

void AlertsView::loadAlerts()
{
    m_alerts = m_db->allAlerts();
    m_table->clearSelection();
    m_table->setRowCount(m_alerts.size());

    for (int row = 0; row < m_alerts.size(); row++) {
        const Alert &a = m_alerts[row];

        m_table->setItem(row, 0, new QTableWidgetItem(a.timestamp().toString("yyyy-MM-dd HH:mm")));
        m_table->setItem(row, 1, new QTableWidgetItem(a.type()));
        m_table->setItem(row, 2, new QTableWidgetItem(a.message()));

        QTableWidgetItem *severityItem = new QTableWidgetItem(a.severity());
        if (a.severity() == "High")
            severityItem->setForeground(QColor("#ef4444"));
        else if (a.severity() == "Medium")
            severityItem->setForeground(QColor("#f59e0b"));
        else
            severityItem->setForeground(QColor("#3b82f6"));
        m_table->setItem(row, 3, severityItem);

        QTableWidgetItem *statusItem =
            new QTableWidgetItem(a.acknowledged() ? "Acknowledged" : "Unacknowledged");
        statusItem->setForeground(QColor(a.acknowledged() ? "#22c55e" : "#ef4444"));
        m_table->setItem(row, 4, statusItem);
    }
}

void AlertsView::acknowledgeSelected()
{
    QList<QTableWidgetSelectionRange> ranges = m_table->selectedRanges();
    if (ranges.isEmpty())
        return;

    int row = ranges.first().topRow();
    if (row < 0 || row >= m_alerts.size())
        return;

    m_db->acknowledgeAlert(m_alerts[row].id());
    loadAlerts();
    m_table->selectRow(row);
}