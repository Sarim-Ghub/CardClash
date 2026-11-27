// LobbyPage.h
// The room before a LAN match: who is in the room, who is ready, and who is
// waiting in the queue. The host can add computer players, remove players
// and start the match. A joined player can mark themselves ready.

#ifndef CARDCLASH_LOBBYPAGE_H
#define CARDCLASH_LOBBYPAGE_H

#include <QPointer>
#include <QWidget>

class NetworkClient;
class NetworkHost;
class QLabel;
class QListWidget;
class QPushButton;

class LobbyPage : public QWidget {
    Q_OBJECT

public:
    explicit LobbyPage(QWidget* parent = nullptr);

    void showAsHost(NetworkHost* host);
    void showAsClient(NetworkClient* client);
    void showMessage(const QString& text, bool error);

signals:
    void startClicked();
    void leaveClicked();

private:
    QPointer<NetworkHost> host_;
    QPointer<NetworkClient> client_;
    bool ready_;
    QLabel* title_;
    QLabel* info_;
    QListWidget* seats_;
    QLabel* queueTitle_;
    QListWidget* queue_;
    QPushButton* addComputer_;
    QPushButton* remove_;
    QPushButton* ready_Button_;
    QPushButton* start_;
    QLabel* message_;
    QLabel* startHint_;

    void refresh();
    void showLog(const QString& text);
};

#endif
