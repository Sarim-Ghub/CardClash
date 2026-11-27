// LobbyPage.cpp

#include "LobbyPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "../network/NetworkClient.h"
#include "../network/NetworkHost.h"

LobbyPage::LobbyPage(QWidget* parent) : QWidget(parent), ready_(false)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(640);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(10);

    title_ = new QLabel;
    title_->setObjectName("title");
    info_ = new QLabel;
    info_->setObjectName("subtitle");
    info_->setWordWrap(true);
    info_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(title_);
    layout->addWidget(info_);
    layout->addSpacing(6);

    auto* seatsTitle = new QLabel("Players (max 4)");
    seatsTitle->setObjectName("sectionTitle");
    layout->addWidget(seatsTitle);
    seats_ = new QListWidget;
    seats_->setFixedHeight(170);
    layout->addWidget(seats_);

    queueTitle_ = new QLabel;
    queueTitle_->setObjectName("muted");
    layout->addWidget(queueTitle_);
    queue_ = new QListWidget;
    queue_->setFixedHeight(80);
    layout->addWidget(queue_);

    startHint_ = new QLabel;
    startHint_->setObjectName("muted");
    layout->addWidget(startHint_);
    message_ = new QLabel;
    message_->setWordWrap(true);
    layout->addWidget(message_);

    auto* buttons = new QHBoxLayout;
    auto* leave = new QPushButton("Leave Room");
    addComputer_ = new QPushButton("Add Computer");
    remove_ = new QPushButton("Remove Selected");
    remove_->setObjectName("danger");
    ready_Button_ = new QPushButton("I'm Ready");
    start_ = new QPushButton("Start Match");
    start_->setObjectName("primary");
    buttons->addWidget(leave);
    buttons->addStretch();
    buttons->addWidget(addComputer_);
    buttons->addWidget(remove_);
    buttons->addWidget(ready_Button_);
    buttons->addWidget(start_);
    layout->addLayout(buttons);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(leave, &QPushButton::clicked, this, &LobbyPage::leaveClicked);
    connect(start_, &QPushButton::clicked, this, &LobbyPage::startClicked);
    connect(addComputer_, &QPushButton::clicked, this, [this]() {
        QString error;
        if (host_ && !host_->addComputer(error)) {
            showMessage(error, true);
        }
    });
    connect(remove_, &QPushButton::clicked, this, [this]() {
        QListWidgetItem* item = seats_->currentItem();
        QString error;
        if (host_ == nullptr || item == nullptr) {
            showMessage("Select a player first.", true);
            return;
        }
        if (!host_->removeSeat(item->data(Qt::UserRole).toInt(), error)) {
            showMessage(error, true);
        }
    });
    connect(ready_Button_, &QPushButton::clicked, this, [this]() {
        if (client_) {
            ready_ = !ready_;
            client_->setReady(ready_);
            refresh();
        }
    });
}

void LobbyPage::showAsHost(NetworkHost* host)
{
    host_ = host;
    client_ = nullptr;
    message_->clear();
    connect(host, &NetworkHost::lobbyChanged, this, &LobbyPage::refresh, Qt::UniqueConnection);
    connect(host, &NetworkHost::log, this, &LobbyPage::showLog, Qt::UniqueConnection);
    refresh();
}

void LobbyPage::showAsClient(NetworkClient* client)
{
    client_ = client;
    host_ = nullptr;
    ready_ = false;
    message_->clear();
    connect(client, &NetworkClient::lobbyUpdated, this, &LobbyPage::refresh, Qt::UniqueConnection);
    refresh();
}

void LobbyPage::showMessage(const QString& text, bool error)
{
    message_->setObjectName(error ? "error" : "muted");
    message_->style()->unpolish(message_);   // re-apply the style for the new object name
    message_->style()->polish(message_);
    message_->setText(text);
}

void LobbyPage::showLog(const QString& text)
{
    showMessage(text, false);
}

void LobbyPage::refresh()
{
    bool isHost = host_ != nullptr;
    addComputer_->setVisible(isHost);
    remove_->setVisible(isHost);
    start_->setVisible(isHost);
    ready_Button_->setVisible(!isHost);
    startHint_->setVisible(isHost);
    seats_->clear();
    queue_->clear();

    QString room;
    QStringList waiting;
    if (isHost) {
        room = host_->roomCode();
        title_->setText("Room " + room);
        info_->setText("Tell your friends the room code <b>" + room + "</b>, or your IP address: <b>"
                       + host_->localAddresses().join(", ") + "</b> &nbsp;port <b>"
                       + QString::number(host_->port()) + "</b>.");
        for (const LobbySeat& s : host_->seats()) {
            QString text = s.name + (s.isHost ? "   ·   host" : s.isComputer ? "   ·   computer" : "")
                           + (s.isHost || s.isComputer ? "" : s.ready ? "   ·   ready ✓" : "   ·   not ready");
            auto* item = new QListWidgetItem(text);
            item->setData(Qt::UserRole, s.id);
            seats_->addItem(item);
        }
        for (const WaitingPlayer& w : host_->waitingPlayers()) {
            waiting.append(QString::fromStdString(w.name));
        }
        QString reason;
        bool can = host_->canStart(reason);
        start_->setEnabled(can);
        start_->setToolTip(can ? "Deal the cards" : reason);
        startHint_->setText(can ? "Everyone is ready. You can start the match." : reason);
    } else if (client_ != nullptr) {
        const LobbyInfo& lobby = client_->lobby();
        room = lobby.roomCode.isEmpty() ? client_->roomCode() : lobby.roomCode;
        title_->setText("Room " + room);
        if (client_->isWaiting()) {
            info_->setText("The room is full or a match is running. You are in the waiting queue "
                           "and will get a seat as soon as one is free.");
        } else {
            info_->setText("You are in the room. Press \"I'm Ready\" and wait for the host to start the match.");
        }
        for (const LobbyEntry& e : lobby.seats) {
            QString text = e.name + (e.id == client_->playerId() ? "  (you)" : "")
                           + (e.isHost ? "   ·   host" : e.isComputer ? "   ·   computer" : "")
                           + (e.isHost || e.isComputer ? "" : e.ready ? "   ·   ready ✓" : "   ·   not ready");
            seats_->addItem(text);
        }
        waiting = lobby.waiting;
        ready_Button_->setEnabled(!client_->isWaiting());
        ready_Button_->setText(ready_ ? "Not Ready" : "I'm Ready");
    }
    queueTitle_->setText("Waiting queue (first in, first out): " + QString::number(waiting.size())
                         + (waiting.isEmpty() ? "" : " waiting"));
    for (int i = 0; i < waiting.size(); i++) {
        queue_->addItem(QString::number(i + 1) + ".  " + waiting[i]);
    }
}
