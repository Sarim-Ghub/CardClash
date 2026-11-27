// GameController.h
// The bridge between the GUI and the GameEngine.
//
//   GUI widgets --(slot calls)--> GameController --(calls)--> GameEngine
//   GUI widgets <--(signals)----- GameController
//
// The GUI only READS the engine (const reference) and asks the controller
// to perform actions. It never touches a node pointer itself.
// The controller also runs the turn timer, the computer players and the
// private handover between human players on the same device.

#ifndef CARDCLASH_GAMECONTROLLER_H
#define CARDCLASH_GAMECONTROLLER_H

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QTimer>

#include "../engine/GameEngine.h"
#include "../utils/MatchHistoryStore.h"
#include "../utils/Settings.h"

class NetworkHost;
class NetworkClient;
struct TableView;

// Local: everything on this computer (hot-seat and computer players).
// Host:  this computer runs the real engine; LAN players send actions.
// Client: this computer shows a mirror of the host's table and sends actions.
enum class MatchMode { Local, Host, Client };

struct SeatConfig {
    QString name;
    bool isComputer = false;
};

class GameController : public QObject {
    Q_OBJECT

public:
    explicit GameController(QObject* parent = nullptr);
    ~GameController() override;

    // Creates a new engine with these players and starts the match.
    // Returns false and fills 'error' when the setup is invalid.
    bool startLocalMatch(const QList<SeatConfig>& seats, QString& error);
    void rematch();
    void endMatch();                       // back to menu

    // ---- LAN ----
    // Host: start the match with the players sitting in the room.
    bool startHostMatch(NetworkHost* host, QString& error);
    // Client: show the host's match on this computer (the first table
    // update from the host emits matchStarted()).
    void joinAsClient(NetworkClient* client);
    void leaveNetwork();                   // forget host / client (back to local play)
    MatchMode mode() const { return mode_; }

    void setSettings(const AppSettings& settings);
    const AppSettings& settings() const { return settings_; }

    // ---- Read-only state for the GUI ----
    bool hasMatch() const { return engine_ != nullptr; }
    const GameEngine& engine() const { return *engine_; }
    int viewerId() const { return viewerId_; }   // whose hand is shown
    bool isComputer(int playerId) const { return computerIds_.contains(playerId); }
    bool isViewersTurn() const;
    bool isPaused() const { return paused_; }
    bool isHandoverPending() const { return handoverPending_; }
    int secondsLeft() const { return secondsLeft_; }
    int humanCount() const { return humanCount_; }
    QString playerName(int playerId) const;
    const QSet<int>& computerIds() const { return computerIds_; }

    // Finished and abandoned matches are saved as JSON (Match History).
    void setHistoryFolder(const QString& folder) { historyFolder_ = folder; }
    QString lastSavedMatch() const { return lastSavedPath_; }

public slots:
    // Actions for the player whose hand is on screen.
    void playCard(int cardId, CardColor chosenColor);
    void drawCard();
    void passTurn();
    void callClash(int playerId);
    void confirmHandover();                // next human is ready to see cards
    void setPaused(bool paused);

signals:
    void stateChanged();                         // redraw the table
    void notify(const QString& text, bool ok);   // toast message
    void handoverRequired(const QString& nextPlayerName);
    void matchFinished();
    void timerTick(int secondsLeft);
    void matchStarted();                         // LAN client: a match (or rematch) began
    void networkClosed(const QString& reason);   // LAN client: connection is gone

private slots:
    void onTimerTick();
    void runComputerTurn();
    // Host side
    void onRemoteAction(int playerId, const QJsonObject& message);
    void onRemoteDisconnected(int playerId);
    void onRemoteReconnected(int playerId);
    void broadcastState();
    // Client side
    void onHostView(const TableView& view, bool paused, int secondsLeft);
    void onHostTick(int secondsLeft);
    void onHostNotice(const QString& text, bool ok);
    void onConnectionLost(const QString& reason);

private:
    GameEngine* engine_;
    AppSettings settings_;
    QSet<int> computerIds_;
    int humanCount_;
    int viewerId_;
    bool handoverPending_;
    bool paused_;
    int secondsLeft_;
    int lastTurnPlayer_;
    int lastTurnCount_;
    unsigned int seedCounter_;
    QTimer turnTimer_;
    QTimer computerTimer_;
    bool matchSaved_;
    QString historyFolder_;
    QString lastSavedPath_;

    MatchMode mode_;
    NetworkHost* host_;          // not owned (MainWindow owns it)
    NetworkClient* client_;      // not owned
    QSet<int> remoteIds_;        // LAN players (host mode)
    QHash<int, int> historySent_;// how many history moves each LAN player has

    void saveMatch();
    QString publicText(int actorId, const QString& text) const;
    void announce(int actorId, const QString& text, bool ok);

    void handleResult(const ActionResult& result);
    void handleResultOf(int actorId, const ActionResult& result);
    void beginTurnIfChanged();
    void beginTurn();
    void restartTimer();
    int computerDelayMs() const;
};

#endif
