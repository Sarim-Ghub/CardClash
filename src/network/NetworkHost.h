// NetworkHost.h
// The room on the host's computer (host-authoritative LAN play).
//
//   * QTcpServer accepts players; every player has one QTcpSocket.
//   * The host keeps the room: seats (max 4), ready flags, computer seats,
//     and a WAITING QUEUE (our PlayerQueue) for players who arrive when the
//     room is full or a match is already running.
//   * A QUdpSocket answers "is there a room?" broadcasts so clients can find
//     the room without typing an IP address (room code search).
//   * During a match the host only forwards actions to the GameController;
//     the GameEngine on the host decides if a move is legal.

#ifndef CARDCLASH_NETWORKHOST_H
#define CARDCLASH_NETWORKHOST_H

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

#include "../datastructures/PlayerQueue.h"

class QTcpServer;
class QTcpSocket;
class QUdpSocket;

struct LobbySeat {
    int id = -1;
    QString name;
    QString token;              // secret given to the client, used to reconnect
    bool isHost = false;
    bool isComputer = false;
    bool ready = false;
    bool connected = true;
    QTcpSocket* socket = nullptr;   // nullptr for the host and computer seats
};

class NetworkHost : public QObject {
    Q_OBJECT

public:
    explicit NetworkHost(QObject* parent = nullptr);
    ~NetworkHost() override;

    // Opens the room. port 0 = let the system choose (used by the tests).
    // lanVisible = false: only this computer can join and there is no room
    // search (used by the tests, so no firewall question pops up).
    bool start(const QString& hostName, quint16 port, QString& error, bool lanVisible = true);
    void close(const QString& reason = "The host closed the room.");
    bool isOpen() const;

    QString roomCode() const { return roomCode_; }
    quint16 port() const;
    QStringList localAddresses() const;       // IPv4 addresses to tell friends

    // ---- Lobby (host controls) ----
    const QList<LobbySeat>& seats() const { return seats_; }
    std::vector<WaitingPlayer> waitingPlayers() const { return waiting_.toVector(); }
    const PlayerQueue& waitingQueue() const { return waiting_; }
    bool addComputer(QString& error);
    bool removeSeat(int playerId, QString& error);   // kick a player or remove a computer
    bool canStart(QString& reason) const;
    int hostPlayerId() const { return 1; }

    // ---- Match ----
    void setInMatch(bool inMatch);
    bool inMatch() const { return inMatch_; }
    void sendTo(int playerId, const QJsonObject& message);
    void sendToAll(const QJsonObject& message);
    QList<int> connectedRemoteIds() const;

signals:
    void lobbyChanged();
    void actionReceived(int playerId, const QJsonObject& message);
    void playerDisconnected(int playerId);
    void playerReconnected(int playerId);
    void log(const QString& text);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onSocketClosed();
    void onDiscoveryRequest();

private:
    struct Connection {
        QByteArray buffer;
        int lastMsgId = 0;        // duplicate protection
        int badLines = 0;
        int playerId = -1;        // -1 until "hello" was accepted
        bool waiting = false;     // true while in the waiting queue
        QString name;
    };

    QTcpServer* server_;
    QUdpSocket* discovery_;
    QList<LobbySeat> seats_;
    PlayerQueue waiting_;
    QHash<QTcpSocket*, Connection> connections_;
    QString roomCode_;
    int nextId_;
    int nextMsgId_;
    bool inMatch_;

    void handleMessage(QTcpSocket* socket, Connection& conn, const QJsonObject& message);
    void handleHello(QTcpSocket* socket, Connection& conn, const QJsonObject& message);
    void send(QTcpSocket* socket, QJsonObject message);
    void sendLobby();
    void seatFromQueue();
    LobbySeat* seatById(int playerId);
    LobbySeat* seatByToken(const QString& token);
    QTcpSocket* socketOfWaiting(int playerId) const;
    bool nameInUse(const QString& name) const;
    void dropSocket(QTcpSocket* socket, const QString& type, const QString& reason);
};

#endif
