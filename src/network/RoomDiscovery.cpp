// RoomDiscovery.cpp

#include "RoomDiscovery.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QUdpSocket>

#include "Protocol.h"

RoomDiscovery::RoomDiscovery(QObject* parent)
    : QObject(parent), socket_(new QUdpSocket(this))
{
    socket_->setProxy(QNetworkProxy::NoProxy);
    connect(socket_, &QUdpSocket::readyRead, this, &RoomDiscovery::onReply);
    probeTimer_.setInterval(500);          // UDP can get lost, so ask a few times
    connect(&probeTimer_, &QTimer::timeout, this, &RoomDiscovery::sendProbe);
    stopTimer_.setSingleShot(true);
    connect(&stopTimer_, &QTimer::timeout, this, [this]() {
        probeTimer_.stop();
        emit searchFinished();
    });
}

void RoomDiscovery::search(int durationMs)
{
    rooms_.clear();
    emit roomsChanged();
    if (socket_->state() != QAbstractSocket::BoundState) {
        socket_->bind(QHostAddress::AnyIPv4, 0);
    }
    sendProbe();
    probeTimer_.start();
    stopTimer_.start(durationMs);
}

void RoomDiscovery::sendProbe()
{
    // The general broadcast address, every network card's own broadcast
    // address, and this computer itself (a room on the same PC).
    QList<QHostAddress> targets{QHostAddress::Broadcast, QHostAddress::LocalHost};
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp) || !(iface.flags() & QNetworkInterface::CanBroadcast)) {
            continue;
        }
        for (const QNetworkAddressEntry& entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol && !entry.broadcast().isNull()) {
                targets.append(entry.broadcast());
            }
        }
    }
    for (const QHostAddress& target : targets) {
        socket_->writeDatagram(Protocol::DISCOVER_REQUEST, target, Protocol::DISCOVERY_PORT);
    }
}

void RoomDiscovery::onReply()
{
    while (socket_->hasPendingDatagrams()) {
        QNetworkDatagram datagram = socket_->receiveDatagram(4096);
        QJsonObject o = QJsonDocument::fromJson(datagram.data().trimmed()).object();
        RoomInfo room;
        room.roomCode = o.value("room").toString();
        room.hostName = o.value("host").toString();
        room.port = static_cast<quint16>(o.value("port").toInt());
        room.players = o.value("players").toInt();
        room.maxPlayers = o.value("max").toInt(4);
        room.inMatch = o.value("inMatch").toBool();
        QHostAddress sender = datagram.senderAddress();
        bool ok = false;
        QHostAddress v4(sender.toIPv4Address(&ok));
        room.address = ok ? v4.toString() : sender.toString();
        if (room.roomCode.size() != 6 || room.port == 0) {
            continue;
        }
        // The same room can answer on several addresses; keep one entry.
        bool known = false;
        for (RoomInfo& existing : rooms_) {
            if (existing.roomCode == room.roomCode) {
                known = true;
                if (existing.address == "127.0.0.1" && room.address != "127.0.0.1") {
                    existing = room;          // prefer a real network address
                } else {
                    existing.players = room.players;
                    existing.inMatch = room.inMatch;
                }
            }
        }
        if (!known) {
            rooms_.append(room);
        }
        emit roomsChanged();
    }
}

const RoomInfo* RoomDiscovery::findByCode(const QString& code) const
{
    for (const RoomInfo& room : rooms_) {
        if (room.roomCode.compare(code.trimmed(), Qt::CaseInsensitive) == 0) {
            return &room;
        }
    }
    return nullptr;
}
