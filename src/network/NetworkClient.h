// NetworkClient.h
// A player's connection to a LAN room. The client never decides anything
// about the game: it sends what the player clicked and shows what the host
// sends back. If the connection drops during a match it tries to reconnect
// with its secret token, so the player gets the same seat back.

#ifndef CARDCLASH_NETWORKCLIENT_H
#define CARDCLASH_NETWORKCLIENT_H

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "../engine/TableView.h"

class QTcpSocket;

struct LobbyEntry {
    int id = -1;
    QString name;
    bool ready = false;
    bool isHost = false;
    bool isComputer = false;
    bool connected = true;
};

struct LobbyInfo {
    QString roomCode;
    QList<LobbyEntry> seats;
    QStringList waiting;
    bool inMatch = false;
};

class NetworkClient : public QObject {
    Q_OBJECT

public:
    explicit NetworkClient(QObject* parent = nullptr);
    ~NetworkClient() override;

    void connectToRoom(const QString& address, quint16 port, const QString& name);
    void leave();

    bool isConnected() const;
    int playerId() const { return playerId_; }
    bool isWaiting() const { return waiting_; }
    QString roomCode() const { return roomCode_; }
    const LobbyInfo& lobby() const { return lobby_; }

    // Messages to the host
    void setReady(bool ready);
    void sendPlay(int cardId, int color);
    void sendDraw();
    void sendPass();
    void sendClash();

    // Tests use this to check that the host ignores repeated messages.
    void sendRaw(const QJsonObject& message, bool keepMsgId = false);
    int lastMsgId() const { return nextMsgId_; }
    // Tests use this to cut the cable: the client then tries to reconnect.
    void simulateNetworkDrop();

signals:
    void joined(int playerId, bool reconnected);
    void queued(int position, const QString& reason);
    void rejected(const QString& reason);
    void lobbyUpdated(const LobbyInfo& lobby);
    void viewReceived(const TableView& view, bool paused, int secondsLeft);
    void tick(int secondsLeft);
    void notice(const QString& text, bool ok);
    void reconnecting(int attempt);
    void connectionLost(const QString& reason);    // final: back to the menu

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void tryReconnect();

private:
    QTcpSocket* socket_;
    QByteArray buffer_;
    QString address_;
    quint16 port_;
    QString name_;
    QString token_;
    QString roomCode_;
    int playerId_;
    int nextMsgId_;
    int lastHostMsgId_;
    int badLines_;
    bool waiting_;
    bool leaving_;
    bool everJoined_;
    int reconnectAttempts_;
    QTimer reconnectTimer_;
    LobbyInfo lobby_;

    void handle(const QJsonObject& message);
    void finish(const QString& reason);
};

#endif
