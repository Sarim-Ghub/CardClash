// MainWindow.cpp

#include "MainWindow.h"

#include <QApplication>
#include <QCloseEvent>
#include <QMessageBox>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "AppBackground.h"
#include "DataStructureInspector.h"
#include "GameTablePage.h"
#include "HandoverPage.h"
#include "HowToPlayPage.h"
#include "LanPage.h"
#include "LobbyPage.h"
#include "BluetoothPage.h"
#include "SoundPlayer.h"
#include "../network/NetworkClient.h"
#include "../network/NetworkHost.h"
#include "MainMenuPage.h"
#include "MatchHistoryPage.h"
#include "ReplayDialog.h"
#include "SandboxWindow.h"
#include "ResultsPage.h"
#include "SettingsPage.h"
#include "SetupPage.h"

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), host_(nullptr), client_(nullptr)
{
    setWindowTitle("CardClash");
    setMinimumSize(1000, 600);

    controller_ = new GameController(this);
    controller_->setSettings(AppSettings::load());
    sounds_ = new SoundPlayer(controller_, this);

    stack_ = new QStackedWidget;
    menuPage_ = new MainMenuPage;
    setupPage_ = new SetupPage;
    settingsPage_ = new SettingsPage;
    howToPage_ = new HowToPlayPage;
    tablePage_ = new GameTablePage(controller_);
    handoverPage_ = new HandoverPage;
    resultsPage_ = new ResultsPage;
    historyPage_ = new MatchHistoryPage;
    lanPage_ = new LanPage;
    lobbyPage_ = new LobbyPage;
    bluetoothPage_ = new BluetoothPage;
    for (QWidget* page : std::initializer_list<QWidget*>{menuPage_, setupPage_, settingsPage_, howToPage_,
                                                         tablePage_, handoverPage_, resultsPage_, historyPage_,
                                                         lanPage_, lobbyPage_, bluetoothPage_}) {
        stack_->addWidget(page);
    }
    // Every page is see-through and sits on top of one painted background.
    auto* background = new AppBackground;
    auto* backgroundLayout = new QVBoxLayout(background);
    backgroundLayout->setContentsMargins(0, 0, 0, 0);
    backgroundLayout->addWidget(stack_);
    setCentralWidget(background);

    // ---- Main menu ----
    connect(menuPage_, &MainMenuPage::playNowClicked, this, &MainWindow::startQuickMatch);
    connect(menuPage_, &MainMenuPage::localMultiplayerClicked, this, [this]() { showSetup(true); });
    connect(menuPage_, &MainMenuPage::howToPlayClicked, this, &MainWindow::showHowToPlay);
    connect(menuPage_, &MainMenuPage::settingsClicked, this, &MainWindow::showSettings);
    connect(menuPage_, &MainMenuPage::quitClicked, this, &QWidget::close);
    connect(menuPage_, &MainMenuPage::matchHistoryClicked, this, &MainWindow::showMatchHistory);
    connect(menuPage_, &MainMenuPage::inspectorDemoClicked, this, [this]() { openInspector(true); });
    connect(menuPage_, &MainMenuPage::sandboxClicked, this, &MainWindow::openSandbox);
    connect(historyPage_, &MatchHistoryPage::backClicked, this, &MainWindow::showMenu);
    connect(menuPage_, &MainMenuPage::createRoomClicked, this, [this]() { showLan(true); });
    connect(menuPage_, &MainMenuPage::joinRoomClicked, this, [this]() { showLan(false); });
    connect(menuPage_, &MainMenuPage::bluetoothClicked, this, &MainWindow::showBluetooth);
    connect(bluetoothPage_, &BluetoothPage::backClicked, this, &MainWindow::showMenu);
    connect(bluetoothPage_, &BluetoothPage::useLanClicked, this, [this]() { showLan(false); });

    // ---- LAN ----
    connect(lanPage_, &LanPage::backClicked, this, &MainWindow::showMenu);
    connect(lanPage_, &LanPage::hostRequested, this, &MainWindow::openRoom);
    connect(lanPage_, &LanPage::joinRequested, this, &MainWindow::joinRoom);
    connect(lobbyPage_, &LobbyPage::startClicked, this, &MainWindow::startLanMatch);
    connect(lobbyPage_, &LobbyPage::leaveClicked, this, [this]() {
        leaveNetwork();
        showMenu();
    });
    connect(controller_, &GameController::matchStarted, this, [this]() {
        // LAN client: the host dealt the cards (first match or rematch).
        if (!matchInspector_.isNull()) {
            matchInspector_->refresh();
        }
        showTable();
    });

    // ---- Setup / settings / how to play ----
    connect(setupPage_, &SetupPage::backClicked, this, &MainWindow::showMenu);
    connect(setupPage_, &SetupPage::startRequested, this, [this](const QList<SeatConfig>& seats) {
        startMatch(seats);
    });
    connect(settingsPage_, &SettingsPage::backClicked, this, &MainWindow::showMenu);
    connect(settingsPage_, &SettingsPage::saved, controller_, &GameController::setSettings);
    connect(howToPage_, &HowToPlayPage::backClicked, this, &MainWindow::showMenu);

    // ---- Game flow ----
    connect(controller_, &GameController::handoverRequired, this, &MainWindow::onHandoverRequired);
    connect(controller_, &GameController::matchFinished, this, &MainWindow::onMatchFinished);
    connect(handoverPage_, &HandoverPage::clashClicked, controller_, &GameController::callClash);
    connect(handoverPage_, &HandoverPage::readyClicked, this, [this]() {
        controller_->confirmHandover();
        showTable();
    });
    connect(tablePage_, &GameTablePage::restartRequested, this, [this]() {
        if (controller_->mode() != MatchMode::Local) {
            tablePage_->hidePauseMenu();
            tablePage_->showNotification("Restart is only available in local matches.", false);
            return;
        }
        if (!lastSeats_.isEmpty()) {
            startMatch(lastSeats_);
        }
    });
    connect(tablePage_, &GameTablePage::quitToMenuRequested, this, &MainWindow::leaveMatch);
    connect(tablePage_, &GameTablePage::inspectorRequested, this, [this]() { openInspector(false); });
    connect(resultsPage_, &ResultsPage::replayClicked, this, &MainWindow::openReplayOfCurrentMatch);
    connect(resultsPage_, &ResultsPage::menuClicked, this, &MainWindow::leaveMatch);
    connect(resultsPage_, &ResultsPage::rematchClicked, this, [this]() {
        if (controller_->mode() == MatchMode::Client) {
            QMessageBox::information(this, "Rematch",
                                     "Only the host can start a rematch. Stay on this screen: "
                                     "the table opens by itself when the host starts it.");
            return;
        }
        controller_->rematch();
        if (!controller_->isHandoverPending()) {
            showTable();
        }
    });

    if (controller_->settings().startFullScreen) {
        showFullScreen();
    }
    showMenu();
}

void MainWindow::showMenu()
{
    stack_->setCurrentWidget(menuPage_);
}

void MainWindow::showSetup(bool allHumans)
{
    setupPage_->prepare(controller_->settings().profileName, allHumans);
    stack_->setCurrentWidget(setupPage_);
}

void MainWindow::showSettings()
{
    settingsPage_->load(controller_->settings());
    stack_->setCurrentWidget(settingsPage_);
}

void MainWindow::showHowToPlay()
{
    stack_->setCurrentWidget(howToPage_);
}

QWidget* MainWindow::currentPage() const
{
    return stack_->currentWidget();
}

void MainWindow::showMatchHistory()
{
    historyPage_->reload();
    stack_->setCurrentWidget(historyPage_);
}

void MainWindow::openInspector(bool demo)
{
    QPointer<DataStructureInspector>& window = demo ? demoInspector_ : matchInspector_;
    if (window.isNull()) {
        window = new DataStructureInspector(demo ? nullptr : controller_, this);
    }
    window->refresh();
    window->show();
    window->raise();
    window->activateWindow();
}

void MainWindow::openSandbox()
{
    if (sandbox_.isNull()) {
        sandbox_ = new SandboxWindow(this);
    }
    sandbox_->show();
    sandbox_->raise();
    sandbox_->activateWindow();
}

void MainWindow::openReplayOfCurrentMatch()
{
    if (!controller_->hasMatch()) {
        return;
    }
    ReplayDialog dialog(controller_->engine().history().toVectorForward(), "last match", this);
    dialog.exec();
}

void MainWindow::showTable()
{
    tablePage_->hidePauseMenu();
    tablePage_->refresh();
    stack_->setCurrentWidget(tablePage_);
}

bool MainWindow::startMatch(const QList<SeatConfig>& seats)
{
    QString error;
    // The table must be on screen before the first handover can replace it.
    stack_->setCurrentWidget(tablePage_);
    if (!controller_->startLocalMatch(seats, error)) {
        setupPage_->showError(error);
        stack_->setCurrentWidget(setupPage_);
        return false;
    }
    lastSeats_ = seats;
    if (!controller_->isHandoverPending()) {
        showTable();
    }
    return true;
}

void MainWindow::startQuickMatch()
{
    QList<SeatConfig> seats;
    seats.append({controller_->settings().profileName, false});
    QString name2 = "Nova", name3 = "Orion";
    if (controller_->settings().profileName.compare(name2, Qt::CaseInsensitive) == 0) {
        name2 = "Vega";
    }
    if (controller_->settings().profileName.compare(name3, Qt::CaseInsensitive) == 0) {
        name3 = "Lyra";
    }
    seats.append({name2, true});
    seats.append({name3, true});
    startMatch(seats);
}

void MainWindow::onHandoverRequired(const QString& nextPlayer)
{
    const GameEngine& e = controller_->engine();
    int clashId = e.clashPendingPlayerId();
    QString clashName;
    if (clashId >= 0 && !controller_->isComputer(clashId)) {
        clashName = controller_->playerName(clashId);
    } else {
        clashId = -1;
    }
    handoverPage_->prepare(nextPlayer, clashId, clashName);
    stack_->setCurrentWidget(handoverPage_);
}

void MainWindow::onMatchFinished()
{
    // Short pause so everyone sees the last card, then the results.
    int delay = controller_->settings().reducedMotion ? 400 : 1200;
    QTimer::singleShot(delay, this, [this]() {
        if (controller_->hasMatch() && controller_->engine().phase() == GamePhase::Finished) {
            resultsPage_->showResults(*controller_);
            stack_->setCurrentWidget(resultsPage_);
        }
    });
}

void MainWindow::leaveMatch()
{
    controller_->endMatch();
    leaveNetwork();
    if (!matchInspector_.isNull()) {
        matchInspector_->close();
    }
    showMenu();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    bool inMatch = controller_->hasMatch()
                   && controller_->engine().phase() == GamePhase::Playing
                   && stack_->currentWidget() != menuPage_;
    if (inMatch) {
        controller_->setPaused(true);
        auto answer = QMessageBox::question(this, "Leave CardClash?",
                                            "A match is in progress. Quit anyway?");
        if (answer != QMessageBox::Yes) {
            controller_->setPaused(false);
            event->ignore();
            return;
        }
    }
    controller_->endMatch();
    leaveNetwork();
    event->accept();
}

// ---------------------------------------------------------------------
// LAN
// ---------------------------------------------------------------------

void MainWindow::showBluetooth()
{
    bluetoothPage_->prepare(controller_->settings().profileName);
    stack_->setCurrentWidget(bluetoothPage_);
}

void MainWindow::showLan(bool hostMode)
{
    lanPage_->prepare(hostMode, controller_->settings().profileName);
    stack_->setCurrentWidget(lanPage_);
}

bool MainWindow::openRoom(const QString& name, quint16 port)
{
    leaveNetwork();
    host_ = new NetworkHost(this);
    QString error;
    if (!host_->start(name, port, error)) {
        delete host_;
        host_ = nullptr;
        lanPage_->showError(error + " Try another port.");
        return false;
    }
    lobbyPage_->showAsHost(host_);
    stack_->setCurrentWidget(lobbyPage_);
    return true;
}

void MainWindow::joinRoom(const QString& name, const QString& address, quint16 port)
{
    leaveNetwork();
    client_ = new NetworkClient(this);
    connect(client_, &NetworkClient::joined, this, [this](int, bool reconnected) {
        if (controller_->mode() != MatchMode::Client) {
            controller_->joinAsClient(client_);
        }
        if (!reconnected) {
            lobbyPage_->showAsClient(client_);
            stack_->setCurrentWidget(lobbyPage_);
        } else {
            tablePage_->showNotification("Reconnected to the host.", true);
        }
    });
    connect(client_, &NetworkClient::queued, this, [this](int position, const QString& reason) {
        lobbyPage_->showAsClient(client_);
        lobbyPage_->showMessage(reason + " You are number " + QString::number(position)
                                + " in the waiting queue.", false);
        stack_->setCurrentWidget(lobbyPage_);
    });
    connect(client_, &NetworkClient::reconnecting, this, [this](int attempt) {
        tablePage_->showNotification("Connection lost. Reconnecting (try " + QString::number(attempt)
                                     + " of 5) ...", false);
    });
    connect(client_, &NetworkClient::connectionLost, this, &MainWindow::onNetworkLost);
    client_->connectToRoom(address, port, name);
}

void MainWindow::startLanMatch()
{
    if (host_ == nullptr) {
        return;
    }
    QString error;
    stack_->setCurrentWidget(tablePage_);
    if (!controller_->startHostMatch(host_, error)) {
        lobbyPage_->showMessage(error, true);
        stack_->setCurrentWidget(lobbyPage_);
        return;
    }
    showTable();
}

void MainWindow::onNetworkLost(const QString& reason)
{
    QWidget* page = stack_->currentWidget();
    bool beforeJoining = page == lanPage_;
    controller_->endMatch();
    leaveNetwork();
    if (beforeJoining) {
        lanPage_->showError(reason);
        return;
    }
    if (!matchInspector_.isNull()) {
        matchInspector_->close();
    }
    showMenu();
    QMessageBox::information(this, "Room closed", reason);
}

void MainWindow::leaveNetwork()
{
    controller_->leaveNetwork();
    if (host_ != nullptr) {
        host_->close();
        host_->deleteLater();
        host_ = nullptr;
    }
    if (client_ != nullptr) {
        client_->disconnect(this);
        client_->leave();
        client_->deleteLater();
        client_ = nullptr;
    }
}
