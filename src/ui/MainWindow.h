// MainWindow.h
// Holds every screen in a QStackedWidget and switches between them.
// Owns the GameController.

#ifndef CARDCLASH_MAINWINDOW_H
#define CARDCLASH_MAINWINDOW_H

#include <QMainWindow>
#include <QPointer>

#include "../controllers/GameController.h"

class QStackedWidget;
class MainMenuPage;
class SetupPage;
class SettingsPage;
class HowToPlayPage;
class GameTablePage;
class HandoverPage;
class ResultsPage;
class MatchHistoryPage;
class DataStructureInspector;
class SandboxWindow;
class LanPage;
class LobbyPage;
class BluetoothPage;
class SoundPlayer;
class NetworkHost;
class NetworkClient;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Used by the screenshot tour (see main.cpp).
    GameController* controller() { return controller_; }
    void showMenu();
    void showSetup(bool allHumans);
    void showSettings();
    void showHowToPlay();
    void showTable();
    void showMatchHistory();
    void openInspector(bool demo);
    void openSandbox();
    void openReplayOfCurrentMatch();
    QWidget* currentPage() const;
    bool startMatch(const QList<SeatConfig>& seats);
    void showLan(bool hostMode);
    void showBluetooth();
    // LAN (used by the screenshot tour too)
    bool openRoom(const QString& name, quint16 port);
    void joinRoom(const QString& name, const QString& address, quint16 port);
    NetworkHost* networkHost() const { return host_; }
    void startLanMatch();
    void leaveNetwork();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    GameController* controller_;
    QStackedWidget* stack_;
    MainMenuPage* menuPage_;
    SetupPage* setupPage_;
    SettingsPage* settingsPage_;
    HowToPlayPage* howToPage_;
    GameTablePage* tablePage_;
    HandoverPage* handoverPage_;
    ResultsPage* resultsPage_;
    MatchHistoryPage* historyPage_;
    QPointer<DataStructureInspector> matchInspector_;
    QPointer<DataStructureInspector> demoInspector_;
    QPointer<SandboxWindow> sandbox_;
    QList<SeatConfig> lastSeats_;
    LanPage* lanPage_;
    LobbyPage* lobbyPage_;
    BluetoothPage* bluetoothPage_;
    SoundPlayer* sounds_;
    NetworkHost* host_;
    NetworkClient* client_;

    void onNetworkLost(const QString& reason);

    void startQuickMatch();
    void onHandoverRequired(const QString& nextPlayer);
    void onMatchFinished();
    void leaveMatch();
};

#endif
