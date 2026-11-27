// LanPage.cpp

#include "LanPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "../network/Protocol.h"
#include "../network/RoomDiscovery.h"

LanPage::LanPage(QWidget* parent)
    : QWidget(parent), hostMode_(true), joinAfterSearch_(false), discovery_(new RoomDiscovery(this))
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    panel_ = new QFrame;
    panel_->setObjectName("panel");
    panel_->setFixedWidth(560);
    auto* panel = panel_;
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    title_ = new QLabel;
    title_->setObjectName("title");
    subtitle_ = new QLabel;
    subtitle_->setObjectName("subtitle");
    subtitle_->setWordWrap(true);
    layout->addWidget(title_);
    layout->addWidget(subtitle_);
    layout->addSpacing(6);

    auto addRow = [&](const QString& label, QWidget* field) {
        auto* row = new QHBoxLayout;
        auto* l = new QLabel(label);
        l->setFixedWidth(150);
        row->addWidget(l);
        row->addWidget(field, 1);
        layout->addLayout(row);
    };
    name_ = new QLineEdit;
    name_->setMaxLength(16);
    name_->setPlaceholderText("Your name");
    addRow("Your name", name_);

    // Join-only widgets are added straight to the panel and hidden in host mode.
    auto* targetLabel = new QLabel("Room code or IP");
    targetLabel->setFixedWidth(150);
    target_ = new QLineEdit;
    target_->setPlaceholderText("e.g. K7QM2X  or  192.168.1.20");
    auto* targetRow = new QHBoxLayout;
    targetRow->addWidget(targetLabel);
    targetRow->addWidget(target_, 1);
    layout->addLayout(targetRow);

    auto* roomsLabel = new QLabel("Rooms on this network");
    roomsLabel->setObjectName("muted");
    searchButton_ = new QPushButton("Search");
    auto* roomsHeader = new QHBoxLayout;
    roomsHeader->addWidget(roomsLabel);
    roomsHeader->addStretch();
    roomsHeader->addWidget(searchButton_);
    layout->addLayout(roomsHeader);
    rooms_ = new QListWidget;
    rooms_->setFixedHeight(130);
    layout->addWidget(rooms_);
    joinWidgets_ = {targetLabel, target_, roomsLabel, searchButton_, rooms_};

    port_ = new QSpinBox;
    port_->setRange(1024, 65535);
    port_->setValue(Protocol::DEFAULT_PORT);
    addRow("Port", port_);

    status_ = new QLabel;
    status_->setObjectName("muted");
    status_->setWordWrap(true);
    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setWordWrap(true);
    layout->addWidget(status_);
    layout->addWidget(error_);

    auto* buttons = new QHBoxLayout;
    auto* back = new QPushButton("Back");
    actionButton_ = new QPushButton;
    actionButton_->setObjectName("primary");
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(actionButton_);
    layout->addLayout(buttons);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(back, &QPushButton::clicked, this, &LanPage::backClicked);
    connect(actionButton_, &QPushButton::clicked, this, &LanPage::onAction);
    connect(searchButton_, &QPushButton::clicked, this, &LanPage::onSearch);
    connect(discovery_, &RoomDiscovery::roomsChanged, this, &LanPage::refreshRooms);
    connect(discovery_, &RoomDiscovery::searchFinished, this, [this]() {
        searchButton_->setEnabled(true);
        if (discovery_->rooms().isEmpty()) {
            showStatus("No rooms found. Both computers must be on the same network "
                       "(and the firewall must allow CardClash). You can also type the host's IP address.");
        } else {
            showStatus(QString::number(discovery_->rooms().size()) + " room(s) found.");
        }
        if (joinAfterSearch_) {
            joinAfterSearch_ = false;
            joinTarget(true);
        }
    });
    connect(rooms_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        target_->setText(item->data(Qt::UserRole).toString());
    });
    connect(rooms_, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem* item) {
        target_->setText(item->data(Qt::UserRole).toString());
        onAction();
    });
}

void LanPage::prepare(bool hostMode, const QString& profileName)
{
    hostMode_ = hostMode;
    joinAfterSearch_ = false;
    if (name_->text().isEmpty()) {
        name_->setText(profileName);
    }
    error_->clear();
    status_->clear();
    actionButton_->setEnabled(true);
    for (QWidget* w : joinWidgets_) {
        w->setVisible(!hostMode);
    }
    if (hostMode) {
        title_->setText("Create Room");
        subtitle_->setText("Host a match for players on the same Wi-Fi or LAN. "
                           "Your computer checks every move, so keep CardClash open until the match ends.");
        actionButton_->setText("Open Room");
    } else {
        title_->setText("Join Room");
        subtitle_->setText("Pick a room found on this network, or type the room code or the host's IP address.");
        actionButton_->setText("Join");
        onSearch();
    }
    fitPanel();
}

void LanPage::showError(const QString& message)
{
    error_->setText(message);
    status_->clear();
    actionButton_->setEnabled(true);
    fitPanel();
}

void LanPage::showStatus(const QString& message)
{
    status_->setText(message);
    fitPanel();
}

void LanPage::fitPanel()
{
    // Wrapped text needs more height than the layout's minimum, so give the
    // panel exactly the height its rows need at this width (no overlapping rows).
    panel_->layout()->activate();
    panel_->setFixedHeight(panel_->layout()->heightForWidth(panel_->width()));
}

void LanPage::onAction()
{
    error_->clear();
    QString error;
    QString name = Protocol::cleanName(name_->text(), error);
    if (name.isEmpty()) {
        showError(error);
        return;
    }
    if (hostMode_) {
        actionButton_->setEnabled(false);
        emit hostRequested(name, static_cast<quint16>(port_->value()));
        return;
    }
    if (target_->text().trimmed().isEmpty()) {
        showError("Type a room code or the host's IP address, or pick a room from the list.");
        return;
    }
    joinTarget(false);
}

void LanPage::joinTarget(bool afterSearch)
{
    QString error;
    QString name = Protocol::cleanName(name_->text(), error);
    QString text = target_->text().trimmed();
    // An IP address or computer name is used directly.
    bool looksLikeCode = text.size() == 6 && !text.contains('.') && !text.contains(':');
    if (!looksLikeCode) {
        actionButton_->setEnabled(false);
        showStatus("Connecting to " + text + " ...");
        emit joinRequested(name, text, static_cast<quint16>(port_->value()));
        return;
    }
    // A room code is looked up with the LAN search.
    const RoomInfo* room = discovery_->findByCode(text);
    if (room != nullptr) {
        actionButton_->setEnabled(false);
        showStatus("Connecting to room " + room->roomCode + " at " + room->address + " ...");
        emit joinRequested(name, room->address, room->port);
        return;
    }
    if (!afterSearch) {
        // Not found yet: search (again) and try once more when it finishes.
        joinAfterSearch_ = true;
        actionButton_->setEnabled(false);
        showStatus("Looking for room " + text.toUpper() + " ...");
        if (searchButton_->isEnabled()) {
            searchButton_->setEnabled(false);
            discovery_->search();
        }
        return;
    }
    showError("No room with code " + text.toUpper() + " was found on this network. "
              "Check the code, or type the host's IP address instead.");
}

void LanPage::onSearch()
{
    searchButton_->setEnabled(false);
    showStatus("Searching for rooms ...");
    discovery_->search();
}

void LanPage::refreshRooms()
{
    rooms_->clear();
    for (const RoomInfo& room : discovery_->rooms()) {
        QString text = room.roomCode + "   ·   " + room.hostName + "'s room   ·   "
                       + QString::number(room.players) + "/" + QString::number(room.maxPlayers) + " players"
                       + (room.inMatch ? "   ·   match running (you will wait in the queue)" : "");
        auto* item = new QListWidgetItem(text);
        item->setData(Qt::UserRole, room.roomCode);
        rooms_->addItem(item);
    }
}
