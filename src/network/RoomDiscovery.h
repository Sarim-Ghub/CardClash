// RoomDiscovery.h
// Finds CardClash rooms on the local network. It sends one small UDP
// broadcast ("is there a room?") and every host answers with its room code,
// name, port and number of players. Used for "join by room code".

#ifndef CARDCLASH_ROOMDISCOVERY_H
#define CARDCLASH_ROOMDISCOVERY_H

#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>

class QUdpSocket;

struct RoomInfo {
    QString roomCode;
    QString hostName;
    QString address;
    quint16 port = 0;
    int players = 0;
    int maxPlayers = 4;
    bool inMatch = false;
};

class RoomDiscovery : public QObject {
    Q_OBJECT

public:
    explicit RoomDiscovery(QObject* parent = nullptr);

    void search(int durationMs = 1500);     // results arrive through roomsChanged
    const QList<RoomInfo>& rooms() const { return rooms_; }
    const RoomInfo* findByCode(const QString& code) const;

signals:
    void roomsChanged();
    void searchFinished();

private slots:
    void onReply();
    void sendProbe();

private:
    QUdpSocket* socket_;
    QTimer probeTimer_;
    QTimer stopTimer_;
    QList<RoomInfo> rooms_;
};

#endif
