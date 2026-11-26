#include "devicesview.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QColor>
#include <QCoreApplication>
#include <algorithm>

DevicesView::DevicesView(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QVBoxLayout *layout = new QVBoxLayout(this);

    QLabel *title = new QLabel("Network Devices");
    title->setObjectName("pageTitle");
    QLabel *subtitle = new QLabel("View and manage devices connected to your network");
    subtitle->setObjectName("pageSubtitle");

    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search by IP, MAC or vendor...");
    m_search->setFixedWidth(240);

    m_scanButton = new QPushButton("Scan Network");
    m_scanButton->setObjectName("scanButton");

    QVBoxLayout *titles = new QVBoxLayout;
    titles->addWidget(title);
    titles->addWidget(subtitle);

    QHBoxLayout *top = new QHBoxLayout;
    top->addLayout(titles);
    top->addStretch();
    top->addWidget(m_search);
    top->addWidget(m_scanButton);
    layout->addLayout(top);

    m_table = new QTableWidget;
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({"IP Address", "MAC Address", "Vendor",
                                        "Device Name", "Status", "First Seen", "Last Seen"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table, 1);

    m_prevButton = new QPushButton("Previous");
    m_prevButton->setObjectName("pageButton");
    m_nextButton = new QPushButton("Next");
    m_nextButton->setObjectName("pageButton");
    m_pageLabel = new QLabel("Page 1 / 1");

    QHBoxLayout *pager = new QHBoxLayout;
    pager->addStretch();
    pager->addWidget(m_prevButton);
    pager->addWidget(m_pageLabel);
    pager->addWidget(m_nextButton);
    layout->addLayout(pager);

    QWidget *detailsPanel = new QWidget;
    detailsPanel->setObjectName("panel");
    QGridLayout *grid = new QGridLayout(detailsPanel);

    QLabel *detailsTitle = new QLabel("Device Details");
    detailsTitle->setObjectName("panelTitle");
    grid->addWidget(detailsTitle, 0, 0, 1, 2);

    auto addRow = [&](int row, const QString &name, QLabel *&valueLabel) {
        QLabel *nameLabel = new QLabel(name);
        nameLabel->setObjectName("detailName");
        valueLabel = new QLabel("-");
                valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(nameLabel, row, 0);
        grid->addWidget(valueLabel, row, 1);
    };
    addRow(1, "IP Address", m_detailIp);
    addRow(2, "MAC Address", m_detailMac);
    addRow(3, "Vendor", m_detailVendor);
    addRow(4, "Device Name", m_detailName);
    addRow(5, "First Seen", m_detailFirst);
    addRow(6, "Last Seen", m_detailLast);
    grid->setColumnStretch(1, 1);

    QWidget *trustPanel = new QWidget;
    trustPanel->setObjectName("panel");
    QVBoxLayout *trustLayout = new QVBoxLayout(trustPanel);

    QLabel *trustTitle = new QLabel("Trust Device");
    trustTitle->setObjectName("panelTitle");

    m_trustButton = new QPushButton("Mark as Trusted");
    m_trustButton->setObjectName("trustButton");
    m_blockButton = new QPushButton("Block Device");
    m_blockButton->setObjectName("blockButton");

    trustLayout->addWidget(trustTitle);
    trustLayout->addWidget(m_trustButton);
    trustLayout->addWidget(m_blockButton);
    m_nameEdit = new QLineEdit;
    m_nameEdit->setPlaceholderText("Device name");
    m_renameButton = new QPushButton("Save Name");
    m_renameButton->setObjectName("pageButton");
    trustLayout->addWidget(m_nameEdit);
    trustLayout->addWidget(m_renameButton);
    trustLayout->addStretch();

    QHBoxLayout *bottom = new QHBoxLayout;
    bottom->addWidget(detailsPanel, 2);
    bottom->addWidget(trustPanel, 1);
    layout->addLayout(bottom);

    m_watchdog = new Watchdog(this);
    connect(m_scanButton, &QPushButton::clicked, this, &DevicesView::startScan);
    connect(m_watchdog, &Watchdog::deviceFound, this, &DevicesView::onDeviceFound);
    connect(m_watchdog, &Watchdog::scanFinished, this, &DevicesView::onScanFinished);
    connect(m_search, &QLineEdit::textChanged, this, &DevicesView::applyFilter);
    connect(m_prevButton, &QPushButton::clicked, this, &DevicesView::goPrevious);
    connect(m_nextButton, &QPushButton::clicked, this, &DevicesView::goNext);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &DevicesView::showDetails);
    connect(m_trustButton, &QPushButton::clicked, this, [this]() {
        setStatusOfSelected("Trusted");
    });
    connect(m_blockButton, &QPushButton::clicked, this, [this]() {
        setStatusOfSelected("Blocked");
    });
    connect(m_renameButton, &QPushButton::clicked, this, &DevicesView::renameSelected);

    loadDevices();
}

void DevicesView::loadDevices()
{
    m_all = m_db->allDevices();
    applyFilter();
}

void DevicesView::applyFilter()
{
    QString text = m_search->text().trimmed();

    m_filtered.clear();
    for (const Device &d : m_all) {
        if (text.isEmpty()
            || d.ip().contains(text, Qt::CaseInsensitive)
            || d.mac().contains(text, Qt::CaseInsensitive)
            || d.vendor().contains(text, Qt::CaseInsensitive)) {
            m_filtered.append(d);
        }
    }

    m_page = 0;
    showPage();
}

void DevicesView::showPage()
{
    m_table->clearSelection();

    int total = m_filtered.size();
    int totalPages = std::max(1, (total + m_pageSize - 1) / m_pageSize);
    m_page = std::min(m_page, totalPages - 1);

    int start = m_page * m_pageSize;
    int end = std::min(start + m_pageSize, total);
    m_table->setRowCount(end - start);

    for (int i = start; i < end; i++) {
        const Device &d = m_filtered[i];
        int row = i - start;

        m_table->setItem(row, 0, new QTableWidgetItem(d.ip()));
        m_table->setItem(row, 1, new QTableWidgetItem(d.mac()));
        m_table->setItem(row, 2, new QTableWidgetItem(d.vendor()));
        m_table->setItem(row, 3, new QTableWidgetItem(d.deviceName()));

        QTableWidgetItem *statusItem = new QTableWidgetItem(d.status());
        if (d.status() == "Trusted")
            statusItem->setForeground(QColor("#22c55e"));
        else if (d.status() == "Suspicious")
            statusItem->setForeground(QColor("#facc15"));
        else if (d.status() == "Blocked")
            statusItem->setForeground(QColor("#ef4444"));
        else
            statusItem->setForeground(QColor("#38bdf8"));
        m_table->setItem(row, 4, statusItem);

        m_table->setItem(row, 5, new QTableWidgetItem(d.firstSeen().toString("yyyy-MM-dd HH:mm")));
        m_table->setItem(row, 6, new QTableWidgetItem(d.lastSeen().toString("yyyy-MM-dd HH:mm")));
    }

    m_pageLabel->setText(QString("Page %1 / %2").arg(m_page + 1).arg(totalPages));
    m_prevButton->setEnabled(m_page > 0);
    m_nextButton->setEnabled(m_page < totalPages - 1);

    showDetails();
}

int DevicesView::selectedIndex() const
{
    QList<QTableWidgetSelectionRange> ranges = m_table->selectedRanges();
    if (ranges.isEmpty())
        return -1;
    return m_page * m_pageSize + ranges.first().topRow();
}

void DevicesView::showDetails()
{
    int index = selectedIndex();
    bool hasSelection = (index >= 0 && index < m_filtered.size());

    m_trustButton->setEnabled(hasSelection);
    m_blockButton->setEnabled(hasSelection);
    m_nameEdit->setEnabled(hasSelection);
    m_renameButton->setEnabled(hasSelection);

    if (!hasSelection) {
                m_nameEdit->clear();
        m_detailIp->setText("-");
        m_detailMac->setText("-");
        m_detailVendor->setText("-");
        m_detailName->setText("-");
        m_detailFirst->setText("-");
        m_detailLast->setText("-");
        return;
    }

    const Device &d = m_filtered[index];
        m_nameEdit->setText(d.deviceName() == "Unknown" ? "" : d.deviceName());
    m_detailIp->setText(d.ip());
    m_detailMac->setText(d.mac());
    m_detailVendor->setText(d.vendor());
    m_detailName->setText(d.deviceName());
    m_detailFirst->setText(d.firstSeen().toString("yyyy-MM-dd HH:mm"));
    m_detailLast->setText(d.lastSeen().toString("yyyy-MM-dd HH:mm"));
}

void DevicesView::setStatusOfSelected(const QString &status)
{
    int index = selectedIndex();
    if (index < 0 || index >= m_filtered.size())
        return;

    Device d = m_filtered[index];
    m_db->setDeviceStatus(d.mac(), status);

    if (status == "Trusted") {
        m_db->addAlert("Device Trusted",
                       "Device marked as trusted: " + d.ip() + " (" + d.mac() + ")",
                       "Info");
    } else {
        m_db->addAlert("Device Blocked",
                       "Device blocked: " + d.ip() + " (" + d.mac() + ")",
                       "Medium");
    }

    loadDevices();
    selectByMac(d.mac());
}

void DevicesView::selectByMac(const QString &mac)
{
    for (int i = 0; i < m_filtered.size(); i++) {
        if (m_filtered[i].mac() == mac) {
            m_page = i / m_pageSize;
            showPage();
            m_table->selectRow(i % m_pageSize);
            return;
        }
    }
}

void DevicesView::goPrevious()
{
    m_page--;
    showPage();
}

void DevicesView::goNext()
{
    m_page++;
    showPage();
}

void DevicesView::startScan()
{
    m_scanButton->setText("Scanning...");
    m_scanButton->setEnabled(false);
    QCoreApplication::processEvents();
    m_watchdog->start();
}

void DevicesView::onDeviceFound(const Device &found)
{
    Device d = found;
    QString prefix = d.mac().left(8).remove(":");
    d.setVendor(m_db->findVendor(prefix));

    bool isNew = m_db->saveDevice(d);
    if (isNew) {
        m_db->addAlert("Unknown Device",
                       "New device connected: " + d.ip() + " (" + d.mac() + ")",
                       "High");
    }
}

void DevicesView::onScanFinished(int count)
{
    Q_UNUSED(count);
    loadDevices();
    m_scanButton->setText("Scan Network");
    m_scanButton->setEnabled(true);
}
void DevicesView::renameSelected()
{
    int index = selectedIndex();
    if (index < 0 || index >= m_filtered.size())
        return;

    QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty())
        return;

    QString mac = m_filtered[index].mac();
    m_db->setDeviceName(mac, name);

    loadDevices();
    selectByMac(mac);
}