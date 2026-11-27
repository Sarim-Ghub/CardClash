// NetworkHost.cpp

#include "NetworkHost.h"

#include <QHostAddress>
#include <QNetworkDatagram>
#include <QNetworkProxy>
#include <QNetworkInterface>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QUuid>

#include "Protocol.h"

namespace {
const int MAX_SEATS = 4;
const int MAX_WAITING = 8;
const int MAX_CONNECTIONS = 16;
const int MAX_BAD_LINES = 20;
}

NetworkHost::NetworkHost(QObject* parent)
    : QObject(parent),
      server_(new QTcpServer(this)),
      discovery_(new QUdpSocket(this)),
      nextId_(2),
      nextMsgId_(0),
      inMatch_(false)
{
    // LAN traffic must go straight to the other computer, never through a
    // system proxy (a proxy cannot reach 192.168.x.x addresses anyway).
    server_->setProxy(QNetworkProxy::NoProxy);
    discovery_->setProxy(QNetworkProxy::NoProxy);
    connect(server_, &QTcpServer::newConnection, this, &NetworkHost::onNewConnection);
    connect(discovery_, &QUdpSocket::readyRead, this, &NetworkHost::onDiscoveryRequest);
}

NetworkHost::~NetworkHost()
{
    close();
}

bool NetworkHost::start(const QString& hostName, quint16 port, QString& error, bool lanVisible)
{
    QString name = Protocol::cleanName(hostName, error);
    if (name.isEmpty()) {
        return false;
    }
    if (!server_->listen(lanVisible ? QHostAddress::Any : QHostAddress::LocalHost, port)) {
        error = "Could not open port " + QString::number(port) + ": " + server_->errorString();
        return false;
    }
    roomCode_ = Protocol::makeRoomCode();
    seats_.clear();
    LobbySeat host;
    host.id = 1;
    host.name = name;
    host.isHost = true;
    host.ready = true;
    seats_.append(host);
    nextId_ = 2;
    inMatch_ = false;

    // Room search is optional: if another program uses the UDP port, players
    // can still join by typing the IP address.
    if (lanVisible && !discovery_->bind(QHostAddress::AnyIPv4, Protocol::DISCOVERY_PORT,
                                       QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        emit log("Room search is not available (UDP port busy). Players can join by IP address.");
    }
    emit log("Room " + roomCode_ + " is open on port " + QString::number(this->port()) + ".");
    emit lobbyChanged();
    return true;
}

void NetworkHost::close(const QString& reason)
{
    if (!server_->isListening() && connections_.isEmpty()) {
        return;
    }
    QList<QTcpSocket*> sockets = connections_.keys();
    for (QTcpSocket* socket : sockets) {
        send(socket, QJsonObject{{"type", "closed"}, {"reason", reason}});
        socket->flush();
        socket->disconnect(this);          // no onSocketClosed for a closing room
        socket->disconnectFromHost();
        socket->deleteLater();
    }
    connections_.clear();
    server_->close();
    discovery_->close();
    waiting_.clear();
    seats_.clear();
    inMatch_ = false;
}

bool NetworkHost::isOpen() const
{
    return server_->isListening();
}

quint16 NetworkHost::port() const
{
    return server_->serverPort();
}

QStringList NetworkHost::localAddresses() const
{
    QStringList list;
    for (const QHostAddress& address : QNetworkInterface::allAddresses()) {
        if (address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback()) {
            list.append(address.toString());
        }
    }
    if (list.isEmpty()) {
        list.append("127.0.0.1");
    }
    return list;
}

// ---------------------------------------------------------------------
// Lobby
// ---------------------------------------------------------------------

bool NetworkHost::addComputer(QString& error)
{
    if (inMatch_) {
        error = "A match is already running.";
        return false;
    }
    if (seats_.size() >= MAX_SEATS) {
        error = "The room is full (4 players).";
        return false;
    }
    const QStringList names = {"Nova", "Orion", "Vega", "Lyra", "Atlas"};
    LobbySeat seat;
    seat.id = nextId_++;
    seat.isComputer = true;
    seat.ready = true;
    for (const QString& candidate : names) {
        if (!nameInUse(candidate)) {
            seat.name = candidate;
            break;
        }
    }
    if (seat.name.isEmpty()) {
        seat.name = "Bot" + QString::number(seat.id);
    }
    seats_.append(seat);
    sendLobby();
    return true;
}

bool NetworkHost::removeSeat(int playerId, QString& error)
{
    if (inMatch_) {
        error = "Players cannot be removed during a match.";
        return false;
    }
    for (int i = 0; i < seats_.size(); i++) {
        if (seats_[i].id != playerId) {
            continue;
        }
        if (seats_[i].isHost) {
            error = "The host cannot be removed.";
            return false;
        }
        QTcpSocket* socket = seats_[i].socket;
        QString name = seats_[i].name;
        seats_.removeAt(i);
        if (socket != nullptr) {
            send(socket, QJsonObject{{"type", "kicked"}, {"reason", "The host removed you from the room."}});
            socket->flush();
            connections_[socket].playerId = -1;    // already handled here
            socket->disconnectFromHost();
            emit log(name + " was removed from the room.");
        }
        seatFromQueue();
        sendLobby();
        return true;
    }
    error = "No such player in the room.";
    return false;
}

bool NetworkHost::canStart(QString& reason) const
{
    if (seats_.size() < 2) {
        reason = "At least 2 players are needed.";
        return false;
    }
    for (const LobbySeat& seat : seats_) {
        if (!seat.connected) {
            reason = seat.name + " is not connected.";
            return false;
        }
        if (!seat.ready) {
            reason = "Waiting for " + seat.name + " to be ready.";
            return false;
        }
    }
    return true;
}

void NetworkHost::setInMatch(bool inMatch)
{
    inMatch_ = inMatch;
    if (!inMatch_) {
        // Back in the lobby: free seats of players who left during the match.
        for (int i = seats_.size() - 1; i >= 0; i--) {
            if (!seats_[i].connected) {
                seats_.removeAt(i);
            }
        }
        seatFromQueue();
    }
    sendLobby();
}

QList<int> NetworkHost::connectedRemoteIds() const
{
    QList<int> ids;
    for (const LobbySeat& seat : seats_) {
        if (seat.socket != nullptr && seat.connected) {
            ids.append(seat.id);
        }
    }
    return ids;
}

void NetworkHost::sendTo(int playerId, const QJsonObject& message)
{
    LobbySeat* seat = seatById(playerId);
    if (seat != nullptr && seat->socket != nullptr && seat->connected) {
        send(seat->socket, message);
    }
}

void NetworkHost::sendToAll(const QJsonObject& message)
{
    for (int id : connectedRemoteIds()) {
        sendTo(id, message);
    }
}

// ---------------------------------------------------------------------
// Sockets
// ---------------------------------------------------------------------

void NetworkHost::onNewConnection()
{
    while (server_->hasPendingConnections()) {
        QTcpSocket* socket = server_->nextPendingConnection();
        if (connections_.size() >= MAX_CONNECTIONS) {
            socket->write(Protocol::encode(QJsonObject{{"type", "reject"}, {"msgId", ++nextMsgId_},
                                                       {"reason", "Too many connections."}}));
            socket->disconnectFromHost();
            socket->deleteLater();
            continue;
        }
        connections_.insert(socket, Connection());
        connect(socket, &QTcpSocket::readyRead, this, &NetworkHost::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &NetworkHost::onSocketClosed);
    }
}

void NetworkHost::onReadyRead()
{
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket == nullptr || !connections_.contains(socket)) {
        return;
    }
    Connection& conn = connections_[socket];
    conn.buffer.append(socket->readAll());
    QList<QJsonObject> messages;
    if (!Protocol::takeMessages(conn.buffer, messages, conn.badLines) || conn.badLines > MAX_BAD_LINES) {
        dropSocket(socket, "reject", "Too much invalid data.");
        return;
    }
    for (const QJsonObject& message : messages) {
        if (!connections_.contains(socket)) {
            return;                          // dropped while handling an earlier message
        }
        handleMessage(socket, connections_[socket], message);
    }
}

void NetworkHost::handleMessage(QTcpSocket* socket, Connection& conn, const QJsonObject& message)
{
    // Duplicate protection: message ids must keep increasing.
    int msgId = message.value("msgId").toInt(0);
    if (msgId <= conn.lastMsgId) {
        emit log("Ignored a duplicate message.");
        return;
    }
    conn.lastMsgId = msgId;

    QString type = message.value("type").toString();
    if (type == "hello") {
        if (conn.playerId == -1) {
            handleHello(socket, conn, message);
        }
        return;
    }
    if (conn.playerId == -1) {
        return;                              // must say hello first
    }
    if (type == "leave") {
        socket->disconnectFromHost();        // handled in onSocketClosed
        return;
    }
    if (conn.waiting) {
        return;                              // waiting players can only leave
    }
    LobbySeat* seat = seatById(conn.playerId);
    if (seat == nullptr) {
        return;
    }
    if (type == "ready" && !inMatch_) {
        seat->ready = message.value("ready").toBool();
        sendLobby();
    } else if (type == "action" && inMatch_) {
        emit actionReceived(seat->id, message);
    }
}

void NetworkHost::handleHello(QTcpSocket* socket, Connection& conn, const QJsonObject& message)
{
    if (message.value("version").toInt() != Protocol::VERSION) {
        dropSocket(socket, "reject", "This CardClash version does not match the host.");
        return;
    }

    // Reconnect: a known token gets its old seat back.
    QString token = message.value("token").toString();
    LobbySeat* old = token.isEmpty() ? nullptr : seatByToken(token);
    if (old != nullptr && !old->connected) {
        old->connected = true;
        old->socket = socket;
        conn.playerId = old->id;
        conn.name = old->name;
        send(socket, QJsonObject{{"type", "welcome"}, {"playerId", old->id}, {"token", old->token},
                                 {"room", roomCode_}, {"reconnected", true}});
        emit log(old->name + " reconnected.");
        sendLobby();
        emit playerReconnected(old->id);
        return;
    }

    QString error;
    QString name = Protocol::cleanName(message.value("name").toString(), error);
    if (name.isEmpty()) {
        dropSocket(socket, "reject", error);
        return;
    }
    if (nameInUse(name)) {
        dropSocket(socket, "reject", "The name \"" + name + "\" is already used in this room.");
        return;
    }

    int id = nextId_++;
    conn.playerId = id;
    conn.name = name;
    if (!inMatch_ && seats_.size() < MAX_SEATS) {
        LobbySeat seat;
        seat.id = id;
        seat.name = name;
        seat.token = QUuid::createUuid().toString(QUuid::WithoutBraces);
        seat.socket = socket;
        seats_.append(seat);
        send(socket, QJsonObject{{"type", "welcome"}, {"playerId", id}, {"token", seat.token},
                                 {"room", roomCode_}, {"reconnected", false}});
        emit log(name + " joined the room.");
        sendLobby();
        return;
    }

    // Room full or match running -> waiting queue (FIFO).
    if (waiting_.size() >= MAX_WAITING) {
        dropSocket(socket, "reject", "The room and its waiting queue are full.");
        return;
    }
    WaitingPlayer w;
    w.playerId = id;
    w.name = name.toStdString();
    w.roomCode = roomCode_.toStdString();
    waiting_.enqueue(w);
    conn.waiting = true;
    send(socket, QJsonObject{{"type", "queued"}, {"playerId", id}, {"room", roomCode_},
                             {"position", waiting_.size()},
                             {"reason", inMatch_ ? "A match is running." : "The room is full."}});
    emit log(name + " is waiting in the queue.");
    sendLobby();
}

void NetworkHost::onSocketClosed()
{
    auto* socket = qobject_cast<QTcpSocket*>(sender());
    if (socket == nullptr || !connections_.contains(socket)) {
        return;
    }
    Connection conn = connections_.take(socket);
    socket->deleteLater();
    if (conn.playerId == -1) {
        return;
    }
    if (conn.waiting) {
        waiting_.removeById(conn.playerId);
        sendLobby();
        return;
    }
    for (int i = 0; i < seats_.size(); i++) {
        if (seats_[i].id != conn.playerId) {
            continue;
        }
        if (inMatch_) {
            // Keep the seat so the player can reconnect with the token.
            seats_[i].connected = false;
            seats_[i].socket = nullptr;
            emit log(seats_[i].name + " disconnected.");
            sendLobby();
            emit playerDisconnected(conn.playerId);
        } else {
            emit log(seats_[i].name + " left the room.");
            seats_.removeAt(i);
            seatFromQueue();
            sendLobby();
        }
        return;
    }
}

void NetworkHost::onDiscoveryRequest()
{
    while (discovery_->hasPendingDatagrams()) {
        QNetworkDatagram datagram = discovery_->receiveDatagram(1024);
        if (datagram.data() != Protocol::DISCOVER_REQUEST || !server_->isListening()) {
            continue;
        }
        QJsonObject info{{"room", roomCode_},
                         {"host", seats_.isEmpty() ? QString() : seats_.first().name},
                         {"port", port()},
                         {"players", static_cast<int>(seats_.size())},
                         {"max", MAX_SEATS},
                         {"inMatch", inMatch_}};
        discovery_->writeDatagram(Protocol::encode(info), datagram.senderAddress(), datagram.senderPort());
    }
}

// ---------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------

void NetworkHost::send(QTcpSocket* socket, QJsonObject message)
{
    message.insert("msgId", ++nextMsgId_);
    socket->write(Protocol::encode(message));
}

void NetworkHost::sendLobby()
{
    QJsonArray seats;
    for (const LobbySeat& s : seats_) {
        seats.append(QJsonObject{{"id", s.id}, {"name", s.name}, {"ready", s.ready},
                                 {"host", s.isHost}, {"cpu", s.isComputer}, {"on", s.connected}});
    }
    QJsonArray waiting;
    for (const WaitingPlayer& w : waiting_.toVector()) {
        waiting.append(QString::fromStdString(w.name));
    }
    QJsonObject lobby{{"type", "lobby"}, {"room", roomCode_}, {"seats", seats},
                      {"waiting", waiting}, {"max", MAX_SEATS}, {"inMatch", inMatch_}};
    for (auto it = connections_.begin(); it != connections_.end(); ++it) {
        if (it.value().playerId != -1) {
            send(it.key(), lobby);
        }
    }
    emit lobbyChanged();
}

void NetworkHost::seatFromQueue()
{
    WaitingPlayer next;
    while (!inMatch_ && seats_.size() < MAX_SEATS && waiting_.dequeue(next)) {
        QTcpSocket* socket = socketOfWaiting(next.playerId);
        if (socket == nullptr) {
            continue;                        // left while waiting
        }
        Connection& conn = connections_[socket];
        conn.waiting = false;
        LobbySeat seat;
        seat.id = next.playerId;
        seat.name = QString::fromStdString(next.name);
        seat.token = QUuid::createUuid().toString(QUuid::WithoutBraces);
        seat.socket = socket;
        seats_.append(seat);
        send(socket, QJsonObject{{"type", "welcome"}, {"playerId", seat.id}, {"token", seat.token},
                                 {"room", roomCode_}, {"reconnected", false}});
        emit log(seat.name + " moved from the waiting queue into the room.");
    }
}

LobbySeat* NetworkHost::seatById(int playerId)
{
    for (LobbySeat& seat : seats_) {
        if (seat.id == playerId) {
            return &seat;
        }
    }
    return nullptr;
}

LobbySeat* NetworkHost::seatByToken(const QString& token)
{
    for (LobbySeat& seat : seats_) {
        if (!seat.token.isEmpty() && seat.token == token) {
            return &seat;
        }
    }
    return nullptr;
}

QTcpSocket* NetworkHost::socketOfWaiting(int playerId) const
{
    for (auto it = connections_.begin(); it != connections_.end(); ++it) {
        if (it.value().waiting && it.value().playerId == playerId) {
            return it.key();
        }
    }
    return nullptr;
}

bool NetworkHost::nameInUse(const QString& name) const
{
    for (const LobbySeat& seat : seats_) {
        if (seat.name.compare(name, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    for (auto it = connections_.begin(); it != connections_.end(); ++it) {
        if (it.value().waiting && it.value().name.compare(name, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

void NetworkHost::dropSocket(QTcpSocket* socket, const QString& type, const QString& reason)
{
    send(socket, QJsonObject{{"type", type}, {"reason", reason}});
    socket->flush();
    socket->disconnectFromHost();
}
