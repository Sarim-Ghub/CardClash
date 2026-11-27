// GameEngine.cpp

#include "GameEngine.h"

#include <chrono>

#include "DeckManager.h"
#include "RuleValidator.h"

namespace {
long long nowMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
}

std::string phaseToString(GamePhase phase)
{
    switch (phase) {
    case GamePhase::Setup:    return "Setup";
    case GamePhase::Playing:  return "Playing";
    case GamePhase::Finished: return "Finished";
    }
    return "Unknown";
}

// Face-down placeholder cards in a LAN mirror get ids far above the real deck (0..107).
static const int HIDDEN_ID_START = 100000;

GameEngine::GameEngine()
    : players_(MAX_PLAYERS),
      drawPile_("draw pile"),
      discardPile_("discard pile"),
      phase_(GamePhase::Setup),
      activeColor_(CardColor::Wild),
      stackingEnabled_(false),
      pendingDraw_(0),
      drawnCardId_(-1),
      clashDeclaredId_(-1),
      clashPendingId_(-1),
      winnerId_(-1),
      seed_(0),
      recycleCount_(0),
      mirror_(false),
      nextHiddenId_(HIDDEN_ID_START)
{
}

// =====================================================================
// Setup
// =====================================================================

ActionResult GameEngine::addPlayer(int playerId, const std::string& name, bool isComputer)
{
    if (phase_ == GamePhase::Playing) {
        return ActionResult::fail("Players cannot join while a match is running.");
    }
    if (name.find_first_not_of(" \t") == std::string::npos) {
        return ActionResult::fail("Player name cannot be empty.");
    }
    if (players_.isFull()) {
        return ActionResult::fail("The table is full (4 players maximum).");
    }
    if (players_.searchPlayer(playerId) != nullptr) {
        return ActionResult::fail("A player with this ID already exists.");
    }
    Player player(playerId, name);
    player.isComputer = isComputer;
    if (!players_.addPlayer(player)) {
        return ActionResult::fail("The name \"" + name + "\" is already taken.");
    }
    return ActionResult::success(name + " joined the table.");
}

ActionResult GameEngine::removePlayer(int playerId)
{
    PlayerNode* node = players_.searchPlayer(playerId);
    if (node == nullptr) {
        return ActionResult::fail("Player not found.");
    }
    std::string name = node->player.name;

    if (phase_ == GamePhase::Playing) {
        // The leaving player's cards go back into the draw pile.
        Card card;
        while (node->hand->cardAt(0, card)) {
            node->hand->deleteById(card.id);
            if (card.isWild()) {
                card.color = CardColor::Wild;
            }
            drawPile_.push(card);
        }
        drawPile_.shuffle(seed_ + 1000 + recycleCount_++);
        record(node, "LEAVE", "");
        if (players_.getCurrent() == node) {
            drawnCardId_ = -1;
            clashDeclaredId_ = -1;
        }
        if (clashPendingId_ == playerId) {
            clashPendingId_ = -1;
        }
    }

    players_.removePlayer(playerId);
    // If the current player left and the next one is offline, keep moving.
    PlayerNode* current = players_.getCurrent();
    if (phase_ == GamePhase::Playing && current != nullptr
        && current->player.status == PlayerStatus::Disconnected) {
        players_.moveToNext();
    }
    if (phase_ == GamePhase::Playing) {
        endIfTooFewPlayers();
    }
    return ActionResult::success(name + " left the table.");
}

ActionResult GameEngine::startMatch(unsigned int seed)
{
    if (phase_ == GamePhase::Playing) {
        return ActionResult::fail("A match is already running.");
    }
    if (players_.size() < MIN_PLAYERS) {
        return ActionResult::fail("At least 2 players are needed to start.");
    }
    if (players_.activeCount() != players_.size()) {
        return ActionResult::fail("All players must be connected to start.");
    }

    resetMatchState(seed);

    // ---- Build, shuffle and deal ----
    DeckManager::buildDeck(drawPile_);
    drawPile_.shuffle(seed_);

    // Deal by walking around the circular list: 7 rounds, one card each.
    players_.setCurrent(players_.head()->player.id);
    PlayerNode* walker = players_.getCurrent();
    for (int i = 0; i < players_.size(); i++) {
        walker->hand->clear();
        walker = walker->next;
    }
    for (int round = 0; round < START_HAND_SIZE; round++) {
        for (int i = 0; i < players_.size(); i++) {
            Card card;
            drawPile_.pop(card);
            walker->hand->insertAtEnd(card);
            walker = walker->next;
        }
    }

    // ---- Flip the first card (wild cards are put back and reshuffled) ----
    Card first;
    for (int attempt = 1; ; attempt++) {
        drawPile_.pop(first);
        if (!first.isWild()) {
            break;
        }
        drawPile_.push(first);
        drawPile_.shuffle(seed_ + attempt);
    }
    discardPile_.push(first);
    activeColor_ = first.color;

    phase_ = GamePhase::Playing;
    history_.setLocked(true);     // active match history cannot be edited
    record(players_.getCurrent(), "START", first.toString());

    // ---- The first card also has an effect on the first player ----
    PlayerNode* firstPlayer = players_.getCurrent();
    if (first.type == CardType::Skip) {
        record(firstPlayer, "SKIPPED", "");
        players_.moveToNext();
    } else if (first.type == CardType::Reverse) {
        if (players_.size() == 2) {
            record(firstPlayer, "SKIPPED", "");
            players_.moveToNext();
        } else {
            players_.reverseDirection();       // first player still starts
        }
    } else if (first.type == CardType::DrawTwo) {
        int got = drawMany(firstPlayer, 2);
        record(firstPlayer, "DRAW", std::to_string(got) + " cards (Draw Two)");
        players_.moveToNext();
    }

    return ActionResult::success("Match started. " + players_.getCurrent()->player.name
                                 + " plays first.");
}

void GameEngine::resetMatchState(unsigned int seed)
{
    seed_ = seed;
    recycleCount_ = 0;
    pendingDraw_ = 0;
    drawnCardId_ = -1;
    clashDeclaredId_ = -1;
    clashPendingId_ = -1;
    winnerId_ = -1;
    stats_ = MatchStats();
    stats_.startTimeMs = nowMs();
    history_.setLocked(false);
    history_.clear();
    discardPile_.clear();
    drawPile_.clear();
    if (!players_.isClockwise()) {
        players_.reverseDirection();
    }
}

ActionResult GameEngine::startScenario(const std::vector<std::vector<Card>>& hands,
                                       const Card& top, const std::vector<Card>& drawCards)
{
    if (phase_ == GamePhase::Playing) {
        return ActionResult::fail("A match is already running.");
    }
    if (players_.size() < MIN_PLAYERS || static_cast<int>(hands.size()) != players_.size()) {
        return ActionResult::fail("Scenario needs one hand per player (2-4 players).");
    }
    if (!top.isValid() || top.isWild()) {
        return ActionResult::fail("Scenario top card must be a valid non-wild card.");
    }
    resetMatchState(0);
    players_.setCurrent(players_.head()->player.id);
    PlayerNode* walker = players_.getCurrent();
    for (const std::vector<Card>& hand : hands) {
        walker->hand->clear();
        for (const Card& card : hand) {
            walker->hand->insertAtEnd(card);
        }
        walker = walker->next;
    }
    for (const Card& card : drawCards) {
        drawPile_.push(card);
    }
    discardPile_.push(top);
    activeColor_ = top.color;
    phase_ = GamePhase::Playing;
    history_.setLocked(true);
    record(players_.getCurrent(), "START", top.toString());
    return ActionResult::success("Scenario started.");
}

ActionResult GameEngine::rematch(unsigned int seed)
{
    if (phase_ != GamePhase::Finished) {
        return ActionResult::fail("A rematch is only possible after a match ends.");
    }
    return startMatch(seed);
}

// =====================================================================
// Player actions
// =====================================================================

ActionResult GameEngine::checkTurn(int playerId) const
{
    if (phase_ != GamePhase::Playing) {
        return ActionResult::fail("No match is running.");
    }
    const PlayerNode* node = players_.searchPlayer(playerId);
    if (node == nullptr) {
        return ActionResult::fail("Player not found.");
    }
    if (node->player.status == PlayerStatus::Disconnected) {
        return ActionResult::fail("Disconnected players cannot act.");
    }
    if (players_.getCurrent() != node) {
        return ActionResult::fail("It is not your turn.");
    }
    return ActionResult::success("");
}

ActionResult GameEngine::playCard(int playerId, int cardId, CardColor chosenColor)
{
    if (mirror_) {
        return ActionResult::fail("On a LAN client the host decides every move.");
    }
    ActionResult turn = checkTurn(playerId);
    if (!turn.ok) {
        return turn;
    }
    PlayerNode* player = players_.getCurrent();
    const Card* inHand = player->hand->searchById(cardId);
    if (inHand == nullptr) {
        return ActionResult::fail("That card is not in your hand.");
    }
    if (drawnCardId_ != -1 && cardId != drawnCardId_) {
        return ActionResult::fail("After drawing you may only play the card you drew, or pass.");
    }

    Card card = *inHand;
    Card top;
    discardPile_.peek(top);
    if (!RuleValidator::isPlayable(card, *player->hand, top, activeColor_, pendingDraw_)) {
        if (pendingDraw_ > 0) {
            return ActionResult::fail("You must stack a matching draw card or draw "
                                      + std::to_string(pendingDraw_) + " cards.");
        }
        if (card.type == CardType::WildDrawFour) {
            return ActionResult::fail("Wild Draw Four is only allowed when you have no "
                                      + colorToString(activeColor_) + " card.");
        }
        return ActionResult::fail(card.toString() + " does not match "
                                  + top.toString() + " / " + colorToString(activeColor_) + ".");
    }
    if (card.isWild() && chosenColor == CardColor::Wild) {
        return ActionResult::fail("Choose a colour for the wild card.");
    }

    // ---- The move is valid ----
    applyClashPenalty(playerId);

    player->hand->deleteById(cardId);          // node removed from the hand
    if (card.isWild()) {
        card.color = chosenColor;
    }
    discardPile_.push(card);                   // pushed on the discard stack
    activeColor_ = card.color;
    stats_.cardsPlayed++;
    record(player, "PLAY", card.toString());

    // CLASH bookkeeping: one card left without calling CLASH = vulnerable.
    if (player->hand->count() == 1 && clashDeclaredId_ != playerId) {
        clashPendingId_ = playerId;
    }

    // ---- Winner? ----
    if (player->hand->isEmpty()) {
        finishMatch(player);
        return ActionResult::success(player->player.name + " played the last card and wins!");
    }

    // ---- Special card effects ----
    std::string message = player->player.name + " played " + card.toString() + ".";
    PlayerNode* nextPlayer = players_.peekNext();

    switch (card.type) {
    case CardType::Skip:
        record(nextPlayer, "SKIPPED", "");
        finishTurn(2);
        message += " " + nextPlayer->player.name + " is skipped.";
        break;

    case CardType::Reverse:
        if (players_.activeCount() == 2) {
            // Two players: Reverse works like Skip.
            record(nextPlayer, "SKIPPED", "");
            finishTurn(2);
            message += " Direction reversed, " + player->player.name + " plays again.";
        } else {
            players_.reverseDirection();
            finishTurn(1);
            message += " Direction reversed.";
        }
        break;

    case CardType::DrawTwo:
    case CardType::WildDrawFour: {
        int amount = (card.type == CardType::DrawTwo) ? 2 : 4;
        if (stackingEnabled_) {
            pendingDraw_ += amount;
            finishTurn(1);
            message += " " + nextPlayer->player.name + " must stack or draw "
                       + std::to_string(pendingDraw_) + ".";
        } else {
            int got = drawMany(nextPlayer, amount);
            record(nextPlayer, "DRAW", std::to_string(got) + " cards (" + typeToString(card.type) + ")");
            finishTurn(2);
            message += " " + nextPlayer->player.name + " draws " + std::to_string(got)
                       + " and is skipped.";
        }
        break;
    }

    default:
        finishTurn(1);
        break;
    }
    return ActionResult::success(message);
}

ActionResult GameEngine::drawCard(int playerId)
{
    if (mirror_) {
        return ActionResult::fail("On a LAN client the host decides every move.");
    }
    ActionResult turn = checkTurn(playerId);
    if (!turn.ok) {
        return turn;
    }
    PlayerNode* player = players_.getCurrent();

    // Stacking mode: drawing accepts all stacked penalty cards.
    if (pendingDraw_ > 0) {
        applyClashPenalty(playerId);
        int got = drawMany(player, pendingDraw_);
        record(player, "DRAW", std::to_string(got) + " cards (stacked penalty)");
        pendingDraw_ = 0;
        finishTurn(1);
        return ActionResult::success(player->player.name + " drew " + std::to_string(got)
                                     + " penalty cards.");
    }

    if (drawnCardId_ != -1) {
        return ActionResult::fail("You already drew a card. Play it or pass.");
    }

    applyClashPenalty(playerId);
    Card drawn;
    if (!drawOne(player, drawn)) {
        record(player, "PASS", "no cards left to draw");
        finishTurn(1);
        return ActionResult::success("No cards left to draw. Turn passes.");
    }
    record(player, "DRAW", "1 card");

    Card top;
    discardPile_.peek(top);
    if (RuleValidator::isPlayable(drawn, *player->hand, top, activeColor_, 0)) {
        drawnCardId_ = drawn.id;
        return ActionResult::success("You drew " + drawn.toString()
                                     + ". You can play it or pass.");
    }
    finishTurn(1);
    return ActionResult::success("You drew " + drawn.toString() + ". No valid move, turn passes.");
}

ActionResult GameEngine::passTurn(int playerId)
{
    if (mirror_) {
        return ActionResult::fail("On a LAN client the host decides every move.");
    }
    ActionResult turn = checkTurn(playerId);
    if (!turn.ok) {
        return turn;
    }
    if (drawnCardId_ == -1) {
        return ActionResult::fail("You must draw a card before passing.");
    }
    PlayerNode* player = players_.getCurrent();
    record(player, "PASS", "");
    finishTurn(1);
    return ActionResult::success(player->player.name + " passed.");
}

ActionResult GameEngine::callClash(int playerId)
{
    if (mirror_) {
        return ActionResult::fail("On a LAN client the host decides every move.");
    }
    if (phase_ != GamePhase::Playing) {
        return ActionResult::fail("No match is running.");
    }
    PlayerNode* player = players_.searchPlayer(playerId);
    if (player == nullptr) {
        return ActionResult::fail("Player not found.");
    }

    // Case 1: right after playing the second-last card (before anyone acts).
    if (clashPendingId_ == playerId) {
        clashPendingId_ = -1;
        record(player, "CLASH", "");
        return ActionResult::success(player->player.name + " called CLASH!");
    }

    // Case 2: on your own turn, with two cards, before playing one.
    if (players_.getCurrent() == player && player->hand->count() == 2) {
        if (clashDeclaredId_ == playerId) {
            return ActionResult::fail("You already called CLASH.");
        }
        if (playableCardIds(playerId).empty()) {
            return ActionResult::fail("CLASH needs a playable card.");
        }
        clashDeclaredId_ = playerId;
        record(player, "CLASH", "");
        return ActionResult::success(player->player.name + " called CLASH!");
    }

    return ActionResult::fail("CLASH is only for your last card: call it with 2 cards "
                              "on your turn, or right after playing down to 1 card.");
}

// =====================================================================
// Connection changes
// =====================================================================

ActionResult GameEngine::disconnectPlayer(int playerId)
{
    PlayerNode* player = players_.searchPlayer(playerId);
    if (player == nullptr) {
        return ActionResult::fail("Player not found.");
    }
    if (player->player.status == PlayerStatus::Disconnected) {
        return ActionResult::fail("Player is already disconnected.");
    }
    players_.setStatus(playerId, PlayerStatus::Disconnected);
    if (phase_ == GamePhase::Playing) {
        record(player, "DISCONNECT", "");
        if (clashPendingId_ == playerId) {
            clashPendingId_ = -1;
        }
        if (players_.getCurrent() == player) {
            pendingDraw_ = 0;
            finishTurn(1);
        }
        endIfTooFewPlayers();
    }
    return ActionResult::success(player->player.name + " disconnected.");
}

ActionResult GameEngine::reconnectPlayer(int playerId)
{
    PlayerNode* player = players_.searchPlayer(playerId);
    if (player == nullptr) {
        return ActionResult::fail("Player not found.");
    }
    if (player->player.status == PlayerStatus::Active) {
        return ActionResult::fail("Player is already connected.");
    }
    players_.setStatus(playerId, PlayerStatus::Active);
    if (phase_ == GamePhase::Playing) {
        record(player, "RECONNECT", "");
    }
    return ActionResult::success(player->player.name + " reconnected.");
}

// =====================================================================
// Queries
// =====================================================================

int GameEngine::currentPlayerId() const
{
    const PlayerNode* current = players_.getCurrent();
    return current ? current->player.id : -1;
}

const SinglyLinkedList* GameEngine::handOf(int playerId) const
{
    const PlayerNode* node = players_.searchPlayer(playerId);
    return node ? node->hand : nullptr;
}

int GameEngine::handCount(int playerId) const
{
    const SinglyLinkedList* hand = handOf(playerId);
    return hand ? hand->count() : 0;
}

std::vector<int> GameEngine::playableCardIds(int playerId) const
{
    std::vector<int> ids;
    if (!checkTurn(playerId).ok) {
        return ids;
    }
    const SinglyLinkedList* hand = handOf(playerId);
    Card top;
    discardPile_.peek(top);
    for (const CardNode* node = hand->head(); node != nullptr; node = node->next) {
        if (drawnCardId_ != -1 && node->card.id != drawnCardId_) {
            continue;
        }
        if (RuleValidator::isPlayable(node->card, *hand, top, activeColor_, pendingDraw_)) {
            ids.push_back(node->card.id);
        }
    }
    return ids;
}

bool GameEngine::canDraw(int playerId) const
{
    return checkTurn(playerId).ok && (pendingDraw_ > 0 || drawnCardId_ == -1);
}

bool GameEngine::canPass(int playerId) const
{
    return checkTurn(playerId).ok && drawnCardId_ != -1;
}

// =====================================================================
// Private helpers
// =====================================================================

bool GameEngine::drawOne(PlayerNode* player, Card& drawn)
{
    if (drawPile_.isEmpty()) {
        int recycled = DeckManager::recycleDiscardPile(drawPile_, discardPile_,
                                                       seed_ + 500 + recycleCount_++);
        if (recycled > 0) {
            record(player, "RECYCLE", std::to_string(recycled) + " cards reshuffled");
        }
    }
    if (!drawPile_.pop(drawn)) {
        return false;                       // every card is in someone's hand
    }
    player->hand->insertAtEnd(drawn);       // new node in the hand
    stats_.cardsDrawn++;
    return true;
}

int GameEngine::drawMany(PlayerNode* player, int amount)
{
    int got = 0;
    Card card;
    for (int i = 0; i < amount; i++) {
        if (drawOne(player, card)) {
            got++;
        }
    }
    return got;
}

void GameEngine::finishTurn(int steps)
{
    drawnCardId_ = -1;
    clashDeclaredId_ = -1;
    if (steps == 2) {
        players_.skipNext();
    } else {
        players_.moveToNext();
    }
    stats_.totalTurns++;
}

void GameEngine::applyClashPenalty(int actingPlayerId)
{
    if (clashPendingId_ == -1 || clashPendingId_ == actingPlayerId) {
        return;
    }
    PlayerNode* forgetful = players_.searchPlayer(clashPendingId_);
    clashPendingId_ = -1;
    if (forgetful == nullptr || forgetful->hand->count() != 1) {
        return;
    }
    int got = drawMany(forgetful, CLASH_PENALTY);
    record(forgetful, "PENALTY", std::to_string(got) + " cards (forgot CLASH)");
}

void GameEngine::finishMatch(PlayerNode* winner)
{
    // Winner scores the points left in every other hand.
    int points = 0;
    PlayerNode* node = winner->next;
    while (node != winner) {
        for (const CardNode* c = node->hand->head(); c != nullptr; c = c->next) {
            points += c->card.points();
        }
        node = node->next;
    }
    players_.updatePlayer(winner->player.id, winner->player.name,
                          winner->player.score + points);

    winnerId_ = winner->player.id;
    phase_ = GamePhase::Finished;
    pendingDraw_ = 0;
    drawnCardId_ = -1;
    clashPendingId_ = -1;
    clashDeclaredId_ = -1;
    stats_.endTimeMs = nowMs();
    record(winner, "WIN", "+" + std::to_string(points) + " points");
    history_.setLocked(false);   // finished history may now be edited / cleared
}

void GameEngine::endIfTooFewPlayers()
{
    if (phase_ != GamePhase::Playing || players_.activeCount() >= MIN_PLAYERS) {
        return;
    }
    // Last connected player wins by default.
    PlayerNode* node = players_.getCurrent();
    for (int i = 0; i < players_.size(); i++) {
        if (node->player.status == PlayerStatus::Active) {
            finishMatch(node);
            return;
        }
        node = node->next;
    }
    // Nobody is connected at all: end without a winner.
    phase_ = GamePhase::Finished;
    stats_.endTimeMs = nowMs();
    history_.setLocked(false);
}

void GameEngine::record(const PlayerNode* player, const std::string& action,
                        const std::string& cardInfo)
{
    MoveRecord r;
    r.moveId = history_.nextMoveId();
    r.playerId = player ? player->player.id : -1;
    r.playerName = player ? player->player.name : "";
    r.action = action;
    r.cardInfo = cardInfo;
    r.timestamp = nowMs();
    r.stateSnapshot = snapshot();
    history_.append(r);
}

std::string GameEngine::snapshot() const
{
    // Text form of the whole table after a move. The replay viewer reads it.
    // Format: top=..;color=..;dir=CW|CCW;current=..;draw=N;hands=Name:[c,c]|Name:[c]
    Card top;
    std::string text = "top=" + (discardPile_.peek(top) ? top.toString() : std::string("-"));
    text += ";color=" + colorToString(activeColor_);
    text += std::string(";dir=") + (players_.isClockwise() ? "CW" : "CCW");
    const PlayerNode* current = players_.getCurrent();
    text += ";current=" + (current ? current->player.name : std::string("-"));
    text += ";draw=" + std::to_string(drawPile_.size());
    text += ";hands=";
    const PlayerNode* node = players_.head();
    for (int i = 0; i < players_.size(); i++) {
        if (i > 0) {
            text += "|";
        }
        text += node->player.name + ":[";
        for (const CardNode* c = node->hand->head(); c != nullptr; c = c->next) {
            text += c->card.toString();
            if (c->next != nullptr) {
                text += ",";
            }
        }
        text += "]";
        node = node->next;
    }
    return text;
}

std::string GameEngine::playerName(int playerId) const
{
    const PlayerNode* node = players_.searchPlayer(playerId);
    return node ? node->player.name : "";
}

// ---------------------------------------------------------------------
// LAN views
// ---------------------------------------------------------------------

std::string GameEngine::hiddenSnapshot(const std::string& snapshot, const std::string& viewerName) const
{
    // Replace every card of every OTHER player with "?" so the replay on a
    // client shows hand sizes but not the cards. Format: ...;hands=A:[x,y]|B:[z]
    if (phase_ == GamePhase::Finished) {
        return snapshot;                       // after the match all cards are public
    }
    std::size_t start = snapshot.find(";hands=");
    if (start == std::string::npos) {
        return snapshot;
    }
    std::string result = snapshot.substr(0, start + 7);
    std::string hands = snapshot.substr(start + 7);
    std::size_t pos = 0;
    bool first = true;
    while (pos <= hands.size()) {
        std::size_t bar = hands.find('|', pos);
        std::string part = hands.substr(pos, bar == std::string::npos ? std::string::npos : bar - pos);
        std::size_t colon = part.find(":[");
        if (!first) {
            result += "|";
        }
        first = false;
        if (colon == std::string::npos || part.substr(0, colon) == viewerName) {
            result += part;
        } else {
            std::string cards = part.substr(colon + 2);
            if (!cards.empty() && cards.back() == ']') {
                cards.pop_back();
            }
            int count = cards.empty() ? 0 : 1;
            for (char c : cards) {
                if (c == ',') {
                    count++;
                }
            }
            result += part.substr(0, colon) + ":[";
            for (int i = 0; i < count; i++) {
                result += (i > 0) ? ",?" : "?";
            }
            result += "]";
        }
        if (bar == std::string::npos) {
            break;
        }
        pos = bar + 1;
    }
    return result;
}

TableView GameEngine::makeView(int viewerId, int historyFrom) const
{
    TableView v;
    v.viewerId = viewerId;
    v.phase = static_cast<int>(phase_);
    std::string viewerName = playerName(viewerId);

    const PlayerNode* node = players_.head();
    for (int i = 0; i < players_.size(); i++, node = node->next) {
        PlayerView p;
        p.id = node->player.id;
        p.name = node->player.name;
        p.isComputer = node->player.isComputer;
        p.connected = node->player.status == PlayerStatus::Active;
        p.score = node->player.score;
        p.handCount = node->hand->count();
        // Own hand always; everybody's hand once the match is over (for scoring).
        p.handVisible = (p.id == viewerId) || phase_ == GamePhase::Finished;
        if (p.handVisible) {
            p.hand = node->hand->toVector();
        }
        v.players.push_back(p);
    }
    v.currentPlayerId = currentPlayerId();
    v.clockwise = players_.isClockwise();
    std::vector<Card> topFirst = discardPile_.toVectorTopFirst();
    v.discard.assign(topFirst.rbegin(), topFirst.rend());     // bottom ... top
    v.drawCount = drawPile_.size();
    v.activeColor = static_cast<int>(activeColor_);
    v.pendingDraw = pendingDraw_;
    v.drawnCardId = (currentPlayerId() == viewerId) ? drawnCardId_ : -1;
    v.clashPendingId = clashPendingId_;
    v.winnerId = winnerId_;
    v.stacking = stackingEnabled_;
    v.startTimeMs = stats_.startTimeMs;
    v.endTimeMs = stats_.endTimeMs;
    v.totalTurns = stats_.totalTurns;
    v.cardsPlayed = stats_.cardsPlayed;
    v.cardsDrawn = stats_.cardsDrawn;

    v.historyReset = historyFrom <= 0 || historyFrom > history_.size();
    int index = 0;
    int from = v.historyReset ? 0 : historyFrom;
    for (const HistoryNode* h = history_.head(); h != nullptr; h = h->next, index++) {
        if (index < from) {
            continue;
        }
        MoveRecord r = h->record;
        r.stateSnapshot = hiddenSnapshot(r.stateSnapshot, viewerName);
        v.newHistory.push_back(r);
    }
    return v;
}

Card GameEngine::hiddenCard()
{
    // A valid card object that stands for "a card you cannot see".
    // Only its id matters; the GUI never shows it face up.
    return Card(nextHiddenId_++, CardColor::Red, CardType::Number, 0);
}

ActionResult GameEngine::applyView(const TableView& view)
{
    if (!mirror_ && phase_ != GamePhase::Setup) {
        return ActionResult::fail("Only an empty engine can become a LAN mirror.");
    }
    mirror_ = true;

    // 1) Players (circular linked list). Rebuild only when the seats changed,
    //    otherwise update the existing nodes so the Inspector shows real operations.
    bool sameSeats = players_.size() == static_cast<int>(view.players.size());
    const PlayerNode* walk = players_.head();
    for (std::size_t i = 0; sameSeats && i < view.players.size(); i++, walk = walk->next) {
        sameSeats = walk->player.id == view.players[i].id;
    }
    if (!sameSeats) {
        players_.clear();
        for (const PlayerView& p : view.players) {
            Player player(p.id, p.name);
            player.isComputer = p.isComputer;
            players_.addPlayer(player);
        }
    }
    for (const PlayerView& p : view.players) {
        PlayerNode* node = players_.searchPlayer(p.id);
        if (node == nullptr) {
            return ActionResult::fail("Bad table view from host.");
        }
        if (node->player.score != p.score) {
            players_.updatePlayer(p.id, p.name, p.score);
        }
        PlayerStatus status = p.connected ? PlayerStatus::Active : PlayerStatus::Disconnected;
        if (node->player.status != status) {
            players_.setStatus(p.id, status);
        }

        // 2) Hand (singly linked list): delete cards that left, insert new ones at the end.
        SinglyLinkedList* hand = node->hand;
        if (p.handVisible) {
            std::vector<Card> old = hand->toVector();
            for (const Card& c : old) {
                bool kept = false;
                for (const Card& n : p.hand) {
                    kept = kept || n.id == c.id;
                }
                if (!kept) {
                    hand->deleteById(c.id);
                }
            }
            for (const Card& n : p.hand) {
                if (!hand->contains(n.id)) {
                    hand->insertAtEnd(n);
                }
            }
        } else {
            // Hidden hand: only the number of nodes matters.
            if (!hand->isEmpty() && hand->head()->card.id < HIDDEN_ID_START) {
                hand->clear();                 // was visible (after a match), hide it again
            }
            while (hand->count() > p.handCount) {
                hand->deleteById(hand->head()->card.id);
            }
            while (hand->count() < p.handCount) {
                hand->insertAtEnd(hiddenCard());
            }
        }
    }
    if (view.currentPlayerId != -1) {
        players_.setCurrent(view.currentPlayerId);
    }
    if (players_.isClockwise() != view.clockwise) {
        players_.reverseDirection();
    }

    // 3) Discard pile (stack): push the new cards, rebuild after a reshuffle.
    std::vector<Card> haveTopFirst = discardPile_.toVectorTopFirst();
    std::vector<Card> have(haveTopFirst.rbegin(), haveTopFirst.rend());
    bool prefix = have.size() <= view.discard.size();
    for (std::size_t i = 0; prefix && i < have.size(); i++) {
        prefix = have[i].id == view.discard[i].id && have[i].color == view.discard[i].color;
    }
    if (!prefix) {
        discardPile_.clear();
        have.clear();
    }
    for (std::size_t i = have.size(); i < view.discard.size(); i++) {
        discardPile_.push(view.discard[i]);
    }

    // 4) Draw pile (stack): face-down placeholders, only the size is real.
    Card dummy;
    while (drawPile_.size() > view.drawCount) {
        drawPile_.pop(dummy);
    }
    while (drawPile_.size() < view.drawCount) {
        drawPile_.push(hiddenCard());
    }

    // 5) Simple fields
    phase_ = static_cast<GamePhase>(view.phase);
    activeColor_ = static_cast<CardColor>(view.activeColor);
    pendingDraw_ = view.pendingDraw;
    drawnCardId_ = view.drawnCardId;
    clashPendingId_ = view.clashPendingId;
    winnerId_ = view.winnerId;
    stackingEnabled_ = view.stacking;
    stats_.startTimeMs = view.startTimeMs;
    stats_.endTimeMs = view.endTimeMs;
    stats_.totalTurns = view.totalTurns;
    stats_.cardsPlayed = view.cardsPlayed;
    stats_.cardsDrawn = view.cardsDrawn;

    // 6) History (doubly linked list): append only the new moves.
    if (view.historyReset) {
        history_.setLocked(false);
        history_.clear();
    }
    for (const MoveRecord& r : view.newHistory) {
        history_.append(r);
    }
    return ActionResult::success("Table updated from host.");
}
