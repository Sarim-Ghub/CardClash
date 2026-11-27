// GameController.cpp

#include "GameController.h"

#include <QRandomGenerator>

#include "../engine/ComputerPlayer.h"
#include "../network/NetworkClient.h"
#include "../network/NetworkHost.h"
#include "../network/Protocol.h"

GameController::GameController(QObject* parent)
    : QObject(parent),
      engine_(nullptr),
      humanCount_(0),
      viewerId_(-1),
      handoverPending_(false),
      paused_(false),
      secondsLeft_(0),
      lastTurnPlayer_(-1),
      lastTurnCount_(-1),
      seedCounter_(0),
      matchSaved_(false),
      mode_(MatchMode::Local),
      host_(nullptr),
      client_(nullptr)
{
    turnTimer_.setInterval(1000);
    connect(&turnTimer_, &QTimer::timeout, this, &GameController::onTimerTick);

    computerTimer_.setSingleShot(true);
    connect(&computerTimer_, &QTimer::timeout, this, &GameController::runComputerTurn);

    // Host: every redraw also sends each LAN player their own view.
    connect(this, &GameController::stateChanged, this, &GameController::broadcastState);
    connect(this, &GameController::timerTick, this, [this](int seconds) {
        if (mode_ == MatchMode::Host && host_ != nullptr) {
            host_->sendToAll(QJsonObject{{"type", "tick"}, {"seconds", seconds}});
        }
    });
}

GameController::~GameController()
{
    delete engine_;
}

void GameController::setSettings(const AppSettings& settings)
{
    settings_ = settings;
    if (engine_ != nullptr && engine_->phase() != GamePhase::Playing) {
        engine_->setStackingEnabled(settings_.stackingEnabled);
    }
}

bool GameController::startLocalMatch(const QList<SeatConfig>& seats, QString& error)
{
    if (seats.size() < GameEngine::MIN_PLAYERS || seats.size() > GameEngine::MAX_PLAYERS) {
        error = "Choose between 2 and 4 players.";
        return false;
    }
    int humans = 0;
    for (const SeatConfig& seat : seats) {
        if (!seat.isComputer) {
            humans++;
        }
    }
    if (humans == 0) {
        error = "At least one human player is needed.";
        return false;
    }

    // Build a fresh engine. Player ids are 1..n in seat order.
    GameEngine* engine = new GameEngine();
    engine->setStackingEnabled(settings_.stackingEnabled);
    QSet<int> computers;
    for (int i = 0; i < seats.size(); i++) {
        QString name = seats[i].name.trimmed();
        ActionResult added = engine->addPlayer(i + 1, name.toStdString(), seats[i].isComputer);
        if (!added.ok) {
            error = "Seat " + QString::number(i + 1) + ": " + QString::fromStdString(added.message);
            delete engine;
            return false;
        }
        if (seats[i].isComputer) {
            computers.insert(i + 1);
        }
    }

    seedCounter_ = QRandomGenerator::global()->generate();
    ActionResult started = engine->startMatch(seedCounter_);
    if (!started.ok) {
        error = QString::fromStdString(started.message);
        delete engine;
        return false;
    }

    endMatch();                        // saves an unfinished previous match
    if (mode_ != MatchMode::Local) {
        leaveNetwork();
    }
    delete engine_;                    // previous match (if any)
    engine_ = engine;
    matchSaved_ = false;
    computerIds_ = computers;
    humanCount_ = humans;
    paused_ = false;
    viewerId_ = -1;
    handoverPending_ = false;
    lastTurnPlayer_ = -1;
    lastTurnCount_ = -1;

    // First human seat is the first viewer.
    for (int i = 0; i < seats.size(); i++) {
        if (!seats[i].isComputer) {
            viewerId_ = i + 1;
            break;
        }
    }

    emit notify(QString::fromStdString(started.message), true);
    beginTurnIfChanged();
    emit stateChanged();
    return true;
}

void GameController::rematch()
{
    if (engine_ == nullptr) {
        return;
    }
    if (mode_ == MatchMode::Client) {
        emit notify("Only the host can start a rematch.", false);
        return;
    }
    historySent_.clear();
    engine_->setStackingEnabled(settings_.stackingEnabled);
    ActionResult result = engine_->rematch(++seedCounter_);
    if (!result.ok) {
        emit notify(QString::fromStdString(result.message), false);
        return;
    }
    paused_ = false;
    handoverPending_ = false;
    matchSaved_ = false;
    lastTurnPlayer_ = -1;
    lastTurnCount_ = -1;
    emit notify(QString::fromStdString(result.message), true);
    beginTurnIfChanged();
    emit stateChanged();
}

void GameController::endMatch()
{
    // Leaving or closing during a match: keep it in the history as "Abandoned".
    if (mode_ != MatchMode::Client && engine_ != nullptr && engine_->phase() == GamePhase::Playing
        && engine_->history().size() > 1) {
        saveMatch();
    }
    turnTimer_.stop();
    computerTimer_.stop();
    paused_ = false;
    handoverPending_ = false;
}

bool GameController::isViewersTurn() const
{
    return engine_ != nullptr && engine_->phase() == GamePhase::Playing
        && !handoverPending_ && engine_->currentPlayerId() == viewerId_;
}

QString GameController::playerName(int playerId) const
{
    if (engine_ == nullptr) {
        return QString();
    }
    const PlayerNode* node = engine_->players().searchPlayer(playerId);
    return node ? QString::fromStdString(node->player.name) : QString();
}

// ---------------------------------------------------------------------
// Actions from the GUI
// ---------------------------------------------------------------------

void GameController::playCard(int cardId, CardColor chosenColor)
{
    if (engine_ == nullptr || paused_ || !isViewersTurn()) {
        emit notify("It is not your turn.", false);
        return;
    }
    if (mode_ == MatchMode::Client) {
        client_->sendPlay(cardId, static_cast<int>(chosenColor));            // the host answers with a new table
        return;
    }
    handleResult(engine_->playCard(viewerId_, cardId, chosenColor));
}

void GameController::drawCard()
{
    if (engine_ == nullptr || paused_ || !isViewersTurn()) {
        emit notify("It is not your turn.", false);
        return;
    }
    if (mode_ == MatchMode::Client) {
        client_->sendDraw();            // the host answers with a new table
        return;
    }
    handleResult(engine_->drawCard(viewerId_));
}

void GameController::passTurn()
{
    if (engine_ == nullptr || paused_ || !isViewersTurn()) {
        emit notify("It is not your turn.", false);
        return;
    }
    if (mode_ == MatchMode::Client) {
        client_->sendPass();            // the host answers with a new table
        return;
    }
    handleResult(engine_->passTurn(viewerId_));
}

void GameController::callClash(int playerId)
{
    if (engine_ == nullptr || paused_) {
        return;
    }
    if (mode_ == MatchMode::Client) {
        if (playerId == viewerId_) {
            client_->sendClash();
        }
        return;
    }
    ActionResult result = engine_->callClash(playerId);
    announce(playerId, QString::fromStdString(result.message), result.ok);
    emit stateChanged();
}

void GameController::confirmHandover()
{
    if (!handoverPending_) {
        return;
    }
    handoverPending_ = false;
    restartTimer();
    emit stateChanged();
}

void GameController::setPaused(bool paused)
{
    // A LAN client cannot stop the host's match; its pause menu is only a menu.
    if (engine_ == nullptr || paused_ == paused || mode_ == MatchMode::Client) {
        return;
    }
    paused_ = paused;
    if (paused_) {
        turnTimer_.stop();
        computerTimer_.stop();
    } else if (engine_->phase() == GamePhase::Playing) {
        if (isComputer(engine_->currentPlayerId())) {
            computerTimer_.start(computerDelayMs());
        } else if (!handoverPending_ && settings_.turnSeconds > 0) {
            turnTimer_.start();
        }
    }
    emit stateChanged();
}

// ---------------------------------------------------------------------
// Internal flow
// ---------------------------------------------------------------------

void GameController::handleResult(const ActionResult& result)
{
    handleResultOf(viewerId_, result);
}

void GameController::handleResultOf(int actorId, const ActionResult& result)
{
    announce(actorId, QString::fromStdString(result.message), result.ok);
    if (result.ok) {
        beginTurnIfChanged();
    }
    emit stateChanged();
}

void GameController::beginTurnIfChanged()
{
    if (engine_->phase() != GamePhase::Playing) {
        turnTimer_.stop();
        computerTimer_.stop();
        if (!matchSaved_) {
            saveMatch();
            emit matchFinished();
        }
        return;
    }
    // A new turn starts when the current player or the turn counter changed
    // (the counter also catches "same player again" after a 2-player skip).
    int current = engine_->currentPlayerId();
    int turns = engine_->stats().totalTurns;
    if (current != lastTurnPlayer_ || turns != lastTurnCount_) {
        lastTurnPlayer_ = current;
        lastTurnCount_ = turns;
        beginTurn();
    }
}

void GameController::beginTurn()
{
    turnTimer_.stop();
    int current = engine_->currentPlayerId();

    if (isComputer(current)) {
        if (!paused_) {
            computerTimer_.start(computerDelayMs());
        }
        return;
    }

    // LAN player: the host only runs the turn timer for them.
    if (remoteIds_.contains(current)) {
        restartTimer();
        return;
    }

    // Human turn. With several humans on one device, hide the cards until
    // the next player confirms they are holding the device.
    if (humanCount_ > 1 && current != viewerId_) {
        viewerId_ = current;
        handoverPending_ = true;
        emit handoverRequired(playerName(current));
        return;
    }
    viewerId_ = current;
    restartTimer();
}

void GameController::restartTimer()
{
    turnTimer_.stop();
    secondsLeft_ = settings_.turnSeconds;
    emit timerTick(secondsLeft_);
    if (settings_.turnSeconds > 0 && !paused_) {
        turnTimer_.start();
    }
}

void GameController::onTimerTick()
{
    if (engine_ == nullptr || paused_ || handoverPending_) {
        return;
    }
    secondsLeft_--;
    emit timerTick(secondsLeft_);
    if (secondsLeft_ > 0) {
        return;
    }

    // Time is up: draw a card (if not drawn yet), then pass.
    turnTimer_.stop();
    int current = engine_->currentPlayerId();
    QString name = playerName(current);
    if (engine_->canDraw(current)) {
        engine_->drawCard(current);
    }
    if (engine_->phase() == GamePhase::Playing && engine_->currentPlayerId() == current
        && engine_->canPass(current)) {
        engine_->passTurn(current);
    }
    announce(-1, "Time is up for " + name + ". Turn passed.", false);
    beginTurnIfChanged();
    emit stateChanged();
}

void GameController::runComputerTurn()
{
    if (engine_ == nullptr || paused_ || engine_->phase() != GamePhase::Playing) {
        return;
    }
    int current = engine_->currentPlayerId();
    if (!isComputer(current)) {
        return;
    }
    QString name = playerName(current);
    BotLevel level = static_cast<BotLevel>(settings_.computerLevel);
    int turn = engine_->stats().totalTurns;
    ActionResult result = ComputerPlayer::playTurn(*engine_, level, turn);
    // A computer that drew a playable card plays it on its next step.
    if (result.ok && engine_->phase() == GamePhase::Playing
        && engine_->currentPlayerId() == current && engine_->drawnCardId() != -1) {
        result = ComputerPlayer::playTurn(*engine_, level, turn);
    }
    // Never show which card a computer drew; play messages are public.
    announce(-1, publicText(current, QString::fromStdString(result.message)), result.ok);
    beginTurnIfChanged();
    // Same computer again (e.g. Skip in a 2-player game) -> schedule again.
    if (engine_->phase() == GamePhase::Playing && isComputer(engine_->currentPlayerId())
        && !computerTimer_.isActive() && !paused_) {
        computerTimer_.start(computerDelayMs());
    }
    emit stateChanged();
}

int GameController::computerDelayMs() const
{
    return settings_.reducedMotion ? 500 : 1100;
}

void GameController::saveMatch()
{
    if (engine_ == nullptr || matchSaved_) {
        return;
    }
    if (mode_ == MatchMode::Client) {
        matchSaved_ = true;          // the host keeps the full record of a LAN match
        return;
    }
    lastSavedPath_ = MatchHistoryStore::save(*engine_, computerIds_, historyFolder_);
    matchSaved_ = true;
    if (lastSavedPath_.isEmpty()) {
        emit notify("Could not save this match to the history folder.", false);
    }
}

// ---------------------------------------------------------------------
// Messages: private for the player who acted, public for everyone else
// ---------------------------------------------------------------------

QString GameController::publicText(int actorId, const QString& text) const
{
    // "You drew Red 5 ..." must never reach other players.
    if (text.startsWith("You drew")) {
        return playerName(actorId) + " drew a card.";
    }
    if (text.startsWith("You ")) {
        return QString();            // a hint only for the acting player
    }
    return text;
}

void GameController::announce(int actorId, const QString& text, bool ok)
{
    // On this computer
    if (actorId == -1 || actorId == viewerId_) {
        emit notify(text, ok);
    } else if (ok) {
        emit notify(publicText(actorId, text), ok);
    }
    // To the LAN players (host only). Failed moves go only to the player who tried.
    if (mode_ != MatchMode::Host || host_ == nullptr) {
        return;
    }
    for (int id : remoteIds_) {
        QString message;
        if (id == actorId || actorId == -1) {
            message = text;
        } else if (ok) {
            message = publicText(actorId, text);
        }
        if (!message.isEmpty()) {
            host_->sendTo(id, QJsonObject{{"type", "notice"}, {"text", message}, {"ok", ok}});
        }
    }
}

// ---------------------------------------------------------------------
// LAN: host side
// ---------------------------------------------------------------------

bool GameController::startHostMatch(NetworkHost* host, QString& error)
{
    if (host == nullptr || !host->isOpen()) {
        error = "The room is not open.";
        return false;
    }
    if (!host->canStart(error)) {
        return false;
    }
    GameEngine* engine = new GameEngine();
    engine->setStackingEnabled(settings_.stackingEnabled);
    QSet<int> computers;
    QSet<int> remotes;
    for (const LobbySeat& seat : host->seats()) {
        ActionResult added = engine->addPlayer(seat.id, seat.name.toStdString(), seat.isComputer);
        if (!added.ok) {
            error = seat.name + ": " + QString::fromStdString(added.message);
            delete engine;
            return false;
        }
        if (seat.isComputer) {
            computers.insert(seat.id);
        } else if (!seat.isHost) {
            remotes.insert(seat.id);
        }
    }
    seedCounter_ = QRandomGenerator::global()->generate();
    ActionResult started = engine->startMatch(seedCounter_);
    if (!started.ok) {
        error = QString::fromStdString(started.message);
        delete engine;
        return false;
    }

    endMatch();
    if (mode_ != MatchMode::Local) {
        leaveNetwork();
    }
    delete engine_;
    engine_ = engine;
    mode_ = MatchMode::Host;
    host_ = host;
    connect(host_, &NetworkHost::actionReceived, this, &GameController::onRemoteAction);
    connect(host_, &NetworkHost::playerDisconnected, this, &GameController::onRemoteDisconnected);
    connect(host_, &NetworkHost::playerReconnected, this, &GameController::onRemoteReconnected);
    host_->setInMatch(true);

    matchSaved_ = false;
    computerIds_ = computers;
    remoteIds_ = remotes;
    historySent_.clear();
    humanCount_ = 1;                  // only the host sits at this computer
    viewerId_ = host->hostPlayerId();
    paused_ = false;
    handoverPending_ = false;
    lastTurnPlayer_ = -1;
    lastTurnCount_ = -1;

    announce(-1, QString::fromStdString(started.message), true);
    beginTurnIfChanged();
    emit stateChanged();
    return true;
}

void GameController::broadcastState()
{
    if (mode_ != MatchMode::Host || host_ == nullptr || engine_ == nullptr) {
        return;
    }
    for (int id : host_->connectedRemoteIds()) {
        TableView view = engine_->makeView(id, historySent_.value(id, 0));
        historySent_[id] = engine_->history().size();
        host_->sendTo(id, QJsonObject{{"type", "state"},
                                      {"view", Protocol::viewToJson(view)},
                                      {"paused", paused_},
                                      {"seconds", secondsLeft_}});
    }
}

void GameController::onRemoteAction(int playerId, const QJsonObject& message)
{
    if (engine_ == nullptr || !remoteIds_.contains(playerId)) {
        return;
    }
    if (paused_) {
        host_->sendTo(playerId, QJsonObject{{"type", "notice"}, {"text", "The host paused the match."}, {"ok", false}});
        return;
    }
    // The host engine checks every rule again; the client is never trusted.
    QString action = message.value("action").toString();
    ActionResult result;
    if (action == "play") {
        int color = message.value("color").toInt(static_cast<int>(CardColor::Wild));
        if (color < 0 || color > static_cast<int>(CardColor::Wild)) {
            color = static_cast<int>(CardColor::Wild);
        }
        result = engine_->playCard(playerId, message.value("cardId").toInt(-1), static_cast<CardColor>(color));
    } else if (action == "draw") {
        result = engine_->drawCard(playerId);
    } else if (action == "pass") {
        result = engine_->passTurn(playerId);
    } else if (action == "clash") {
        result = engine_->callClash(playerId);
        announce(playerId, QString::fromStdString(result.message), result.ok);
        emit stateChanged();
        return;
    } else {
        return;
    }
    handleResultOf(playerId, result);
}

void GameController::onRemoteDisconnected(int playerId)
{
    if (engine_ == nullptr || !remoteIds_.contains(playerId)) {
        return;
    }
    historySent_.remove(playerId);
    if (engine_->phase() != GamePhase::Playing) {
        return;
    }
    ActionResult result = engine_->disconnectPlayer(playerId);
    announce(-1, QString::fromStdString(result.message) + (result.ok ? " Waiting for them to reconnect." : ""),
             false);
    if (result.ok) {
        beginTurnIfChanged();
    }
    emit stateChanged();
}

void GameController::onRemoteReconnected(int playerId)
{
    if (engine_ == nullptr || !remoteIds_.contains(playerId)) {
        return;
    }
    historySent_[playerId] = 0;            // send the whole history again
    if (engine_->phase() == GamePhase::Playing) {
        ActionResult result = engine_->reconnectPlayer(playerId);
        announce(-1, QString::fromStdString(result.message), result.ok);
    }
    emit stateChanged();
}

// ---------------------------------------------------------------------
// LAN: client side
// ---------------------------------------------------------------------

void GameController::joinAsClient(NetworkClient* client)
{
    endMatch();
    if (mode_ != MatchMode::Local) {
        leaveNetwork();
    }
    delete engine_;
    engine_ = nullptr;                 // created by the first table update
    mode_ = MatchMode::Client;
    client_ = client;
    computerIds_.clear();
    remoteIds_.clear();
    humanCount_ = 1;
    viewerId_ = client->playerId();
    paused_ = false;
    handoverPending_ = false;
    matchSaved_ = false;
    connect(client_, &NetworkClient::viewReceived, this, &GameController::onHostView);
    connect(client_, &NetworkClient::tick, this, &GameController::onHostTick);
    connect(client_, &NetworkClient::notice, this, &GameController::onHostNotice);
    connect(client_, &NetworkClient::connectionLost, this, &GameController::onConnectionLost);
}

void GameController::onHostView(const TableView& view, bool paused, int secondsLeft)
{
    if (mode_ != MatchMode::Client) {
        return;
    }
    bool first = engine_ == nullptr;
    if (first) {
        engine_ = new GameEngine();
    }
    GamePhase before = engine_->phase();
    ActionResult applied = engine_->applyView(view);
    if (!applied.ok) {
        emit notify(QString::fromStdString(applied.message), false);
        return;
    }
    viewerId_ = view.viewerId;
    paused_ = paused;
    secondsLeft_ = secondsLeft;
    // Remember which players are computers (for labels on the table).
    computerIds_.clear();
    for (const PlayerView& p : view.players) {
        if (p.isComputer) {
            computerIds_.insert(p.id);
        }
    }

    GamePhase now = engine_->phase();
    if (now == GamePhase::Playing && (first || before != GamePhase::Playing)) {
        matchSaved_ = false;
        emit matchStarted();
    }
    emit stateChanged();
    emit timerTick(secondsLeft_);
    if (before == GamePhase::Playing && now == GamePhase::Finished) {
        emit matchFinished();
    }
}

void GameController::onHostTick(int secondsLeft)
{
    secondsLeft_ = secondsLeft;
    emit timerTick(secondsLeft);
}

void GameController::onHostNotice(const QString& text, bool ok)
{
    emit notify(text, ok);
}

void GameController::onConnectionLost(const QString& reason)
{
    turnTimer_.stop();
    emit networkClosed(reason);
}

void GameController::leaveNetwork()
{
    if (host_ != nullptr) {
        disconnect(host_, nullptr, this, nullptr);
    }
    if (client_ != nullptr) {
        disconnect(client_, nullptr, this, nullptr);
    }
    host_ = nullptr;
    client_ = nullptr;
    remoteIds_.clear();
    historySent_.clear();
    mode_ = MatchMode::Local;
}
