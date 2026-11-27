// NetworkClient.cpp

#include "NetworkClient.h"

#include <QJsonArray>
#include <QNetworkProxy>
#include <QTcpSocket>

#include "Protocol.h"

namespace {
const int MAX_RECONNECT_ATTEMPTS = 5;
const int RECONNECT_DELAY_MS = 2000;
}

NetworkClient::NetworkClient(QObject* parent)
    : QObject(parent),
      socket_(new QTcpSocket(this)),
      port_(Protocol::DEFAULT_PORT),
      playerId_(-1),
      nextMsgId_(0),
      lastHostMsgId_(0),
      badLines_(0),
      waiting_(false),
      leaving_(false),
      everJoined_(false),
      reconnectAttempts_(0)
{
    socket_->setProxy(QNetworkProxy::NoProxy);      // talk to the host directly
    connect(socket_, &QTcpSocket::connected, this, &NetworkClient::onConnected);
    connect(socket_, &QTcpSocket::readyRead, this, &NetworkClient::onReadyRead);
    connect(socket_, &QTcpSocket::disconnected, this, &NetworkClient::onDisconnected);
    connect(socket_, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        // A failed connect attempt never emits "disconnected".
        if (socket_->state() == QAbstractSocket::UnconnectedState) {
            onDisconnected();
        }
    });
    reconnectTimer_.setSingleShot(true);
    connect(&reconnectTimer_, &QTimer::timeout, this, &NetworkClient::tryReconnect);
}

NetworkClient::~NetworkClient()
{
    leaving_ = true;
    socket_->disconnect(this);
    socket_->abort();
}

void NetworkClient::connectToRoom(const QString& address, quint16 port, const QString& name)
{
    address_ = address.trimmed();
    port_ = port;
    name_ = name;
    token_.clear();
    playerId_ = -1;
    leaving_ = false;
    everJoined_ = false;
    reconnectAttempts_ = 0;
    socket_->abort();
    socket_->connectToHost(address_, port_);
}

void NetworkClient::leave()
{
    leaving_ = true;
    reconnectTimer_.stop();
    if (socket_->state() == QAbstractSocket::ConnectedState) {
        sendRaw(QJsonObject{{"type", "leave"}});
        socket_->flush();
        socket_->disconnectFromHost();
    } else {
        socket_->abort();
    }
}

bool NetworkClient::isConnected() const
{
    return socket_->state() == QAbstractSocket::ConnectedState && playerId_ != -1;
}

void NetworkClient::setReady(bool ready)
{
    sendRaw(QJsonObject{{"type", "ready"}, {"ready", ready}});
}

void NetworkClient::sendPlay(int cardId, int color)
{
    sendRaw(QJsonObject{{"type", "action"}, {"action", "play"}, {"cardId", cardId}, {"color", color}});
}

void NetworkClient::sendDraw()
{
    sendRaw(QJsonObject{{"type", "action"}, {"action", "draw"}});
}

void NetworkClient::sendPass()
{
    sendRaw(QJsonObject{{"type", "action"}, {"action", "pass"}});
}

void NetworkClient::sendClash()
{
    sendRaw(QJsonObject{{"type", "action"}, {"action", "clash"}});
}

void NetworkClient::sendRaw(const QJsonObject& message, bool keepMsgId)
{
    if (socket_->state() != QAbstractSocket::ConnectedState) {
        return;
    }
    QJsonObject copy = message;
    if (!keepMsgId) {
        copy.insert("msgId", ++nextMsgId_);
    }
    socket_->write(Protocol::encode(copy));
}

void NetworkClient::simulateNetworkDrop()
{
    socket_->abort();
    if (!reconnectTimer_.isActive()) {
        onDisconnected();
    }
}

// ---------------------------------------------------------------------

void NetworkClient::onConnected()
{
    buffer_.clear();
    lastHostMsgId_ = 0;          // a new connection numbers its messages from 1 again
    badLines_ = 0;
    nextMsgId_ = 0;
    reconnectAttempts_ = 0;
    sendRaw(QJsonObject{{"type", "hello"}, {"version", Protocol::VERSION},
                        {"name", name_}, {"token", token_}});
}

void NetworkClient::onReadyRead()
{
    buffer_.append(socket_->readAll());
    QList<QJsonObject> messages;
    if (!Protocol::takeMessages(buffer_, messages, badLines_)) {
        finish("The host sent invalid data.");
        return;
    }
    for (const QJsonObject& message : messages) {
        int msgId = message.value("msgId").toInt(0);
        if (msgId <= lastHostMsgId_) {
            continue;                         // duplicate
        }
        lastHostMsgId_ = msgId;
        handle(message);
        if (leaving_) {
            return;
        }
    }
}

void NetworkClient::handle(const QJsonObject& message)
{
    QString type = message.value("type").toString();
    if (type == "welcome") {
        playerId_ = message.value("playerId").toInt(-1);
        token_ = message.value("token").toString();
        roomCode_ = message.value("room").toString();
        waiting_ = false;
        everJoined_ = true;
        emit joined(playerId_, message.value("reconnected").toBool());
    } else if (type == "queued") {
        playerId_ = message.value("playerId").toInt(-1);
        roomCode_ = message.value("room").toString();
        waiting_ = true;
        emit queued(message.value("position").toInt(), message.value("reason").toString());
    } else if (type == "reject" || type == "kicked" || type == "closed") {
        QString reason = message.value("reason").toString();
        if (type == "reject") {
            emit rejected(reason);
        }
        finish(reason);
    } else if (type == "lobby") {
        lobby_ = LobbyInfo();
        lobby_.roomCode = message.value("room").toString();
        lobby_.inMatch = message.value("inMatch").toBool();
        for (const QJsonValue& v : message.value("seats").toArray()) {
            QJsonObject o = v.toObject();
            LobbyEntry e;
            e.id = o.value("id").toInt(-1);
            e.name = o.value("name").toString();
            e.ready = o.value("ready").toBool();
            e.isHost = o.value("host").toBool();
            e.isComputer = o.value("cpu").toBool();
            e.connected = o.value("on").toBool(true);
            lobby_.seats.append(e);
        }
        for (const QJsonValue& v : message.value("waiting").toArray()) {
            lobby_.waiting.append(v.toString());
        }
        emit lobbyUpdated(lobby_);
    } else if (type == "state") {
        TableView view;
        if (!Protocol::viewFromJson(message.value("view").toObject(), view)) {
            emit notice("Received a damaged table update; waiting for the next one.", false);
            return;
        }
        emit viewReceived(view, message.value("paused").toBool(), message.value("seconds").toInt());
    } else if (type == "tick") {
        emit tick(message.value("seconds").toInt());
    } else if (type == "notice") {
        emit notice(message.value("text").toString(), message.value("ok").toBool());
    }
}

void NetworkClient::onDisconnected()
{
    if (leaving_) {
        return;
    }
    // Lost the connection after joining: try to get the seat back.
    if (everJoined_ && !waiting_ && !token_.isEmpty() && reconnectAttempts_ < MAX_RECONNECT_ATTEMPTS) {
        if (!reconnectTimer_.isActive()) {
            reconnectTimer_.start(RECONNECT_DELAY_MS);
        }
        return;
    }
    finish(everJoined_ ? "Lost the connection to the host."
                       : "Could not connect to " + address_ + ":" + QString::number(port_) + ".");
}

void NetworkClient::tryReconnect()
{
    if (leaving_) {
        return;
    }
    reconnectAttempts_++;
    emit reconnecting(reconnectAttempts_);
    socket_->abort();
    socket_->connectToHost(address_, port_);
}

void NetworkClient::finish(const QString& reason)
{
    if (leaving_) {
        return;
    }
    leaving_ = true;
    reconnectTimer_.stop();
    socket_->abort();
    emit connectionLost(reason);
}
