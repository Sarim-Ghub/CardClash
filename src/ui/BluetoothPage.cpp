// BluetoothPage.cpp

#include "BluetoothPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "../network/BluetoothManager.h"

BluetoothPage::BluetoothPage(QWidget* parent) : QWidget(parent), manager_(new BluetoothManager(this))
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(620);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(10);

    auto* title = new QLabel("Bluetooth (optional)");
    title->setObjectName("title");
    auto* subtitle = new QLabel("Check Bluetooth, find nearby devices and test a connection between two "
                                "CardClash computers. Matches are played over LAN / Wi-Fi.");
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    subtitle->setFixedWidth(620 - 56);
    adapter_ = new QLabel;
    adapter_->setWordWrap(true);
    adapter_->setFixedWidth(620 - 56);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(4);
    layout->addWidget(adapter_);

    auto* listTitle = new QLabel("Nearby devices");
    listTitle->setObjectName("muted");
    layout->addWidget(listTitle);
    devices_ = new QListWidget;
    devices_->setFixedHeight(150);
    layout->addWidget(devices_);

    log_ = new QLabel;
    log_->setWordWrap(true);
    log_->setFixedWidth(620 - 56);
    log_->setMinimumHeight(40);
    layout->addWidget(log_);

    auto* actions = new QHBoxLayout;
    auto* again = new QPushButton("Check again");
    scan_ = new QPushButton("Scan");
    wait_ = new QPushButton("Wait for connection");
    connect_ = new QPushButton("Connect");
    connect_->setToolTip("Connect to the device selected in the list");
    actions->addWidget(again);
    actions->addWidget(scan_);
    actions->addWidget(wait_);
    actions->addWidget(connect_);
    layout->addLayout(actions);

    auto* bottom = new QHBoxLayout;
    auto* back = new QPushButton("Back");
    auto* lan = new QPushButton("Play over LAN instead");
    lan->setObjectName("primary");
    bottom->addWidget(back);
    bottom->addStretch();
    bottom->addWidget(lan);
    layout->addLayout(bottom);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(back, &QPushButton::clicked, this, [this]() {
        manager_->stop();
        emit backClicked();
    });
    connect(lan, &QPushButton::clicked, this, [this]() {
        manager_->stop();
        emit useLanClicked();
    });
    connect(again, &QPushButton::clicked, this, &BluetoothPage::check);
    connect(scan_, &QPushButton::clicked, this, [this]() {
        devices_->clear();
        manager_->startScan();
    });
    connect(wait_, &QPushButton::clicked, this, [this]() { manager_->startServer(playerName_); });
    connect(connect_, &QPushButton::clicked, this, [this]() {
        QListWidgetItem* item = devices_->currentItem();
        if (item == nullptr) {
            say("Select a device from the list first.", true);
            return;
        }
        manager_->connectTo(item->data(Qt::UserRole).toString(), playerName_);
    });

    connect(manager_, &BluetoothManager::deviceFound, this, [this](const QString& name, const QString& address) {
        auto* item = new QListWidgetItem(name + "   ·   " + address);
        item->setData(Qt::UserRole, address);
        devices_->addItem(item);
    });
    connect(manager_, &BluetoothManager::scanFinished, this, [this](int count) {
        say("Scan finished: " + QString::number(count) + " device(s) found.", false);
    });
    connect(manager_, &BluetoothManager::status, this, [this](const QString& text) { say(text, false); });
    connect(manager_, &BluetoothManager::failed, this, [this](const QString& text) { say(text, true); });
    connect(manager_, &BluetoothManager::connectedTo, this, [this](const QString& other) {
        say("Connected over Bluetooth with " + other + ". The connection works. "
            "Start the match itself with Create Room / Join Room (LAN).", false);
    });
}

void BluetoothPage::prepare(const QString& playerName)
{
    playerName_ = playerName;
    devices_->clear();
    log_->clear();
    check();
}

void BluetoothPage::check()
{
    bool ready = false;
    QString text = manager_->checkAdapter(ready);
    adapter_->setObjectName(ready ? "" : "error");
    adapter_->style()->unpolish(adapter_);
    adapter_->style()->polish(adapter_);
    adapter_->setText(text);
    scan_->setEnabled(ready);
    wait_->setEnabled(ready);
    connect_->setEnabled(ready);
}

void BluetoothPage::say(const QString& text, bool error)
{
    log_->setObjectName(error ? "error" : "muted");
    log_->style()->unpolish(log_);
    log_->style()->polish(log_);
    log_->setText(text);
}
