// GameEngine.h
// The complete CardClash rules engine. Plain C++ (no Qt), so it can be
// unit-tested and reused by the local GUI, the LAN host and the bots.
//
// The engine OWNS all game data, and all of it is stored in the custom
// data structures:
//   players_      CircularLinkedList  -> turn order (each node has a hand)
//   PlayerNode::hand SinglyLinkedList -> cards of one player
//   drawPile_     CardStack           -> cards still to be drawn
//   discardPile_  CardStack           -> played cards (top = current card)
//   history_      DoublyLinkedList    -> every move, used by the replay viewer
//
// Every action returns an ActionResult with a message the GUI can show.
// The engine re-checks every rule, even if the GUI already disabled a button.

#ifndef CARDCLASH_GAMEENGINE_H
#define CARDCLASH_GAMEENGINE_H

#include <string>
#include <vector>

#include "../datastructures/CardStack.h"
#include "../datastructures/CircularLinkedList.h"
#include "../datastructures/DoublyLinkedList.h"
#include "TableView.h"

enum class GamePhase {
    Setup,      // adding players
    Playing,    // match in progress
    Finished    // someone won, waiting for rematch
};

struct ActionResult {
    bool ok = false;
    std::string message;

    static ActionResult success(const std::string& text) { return {true, text}; }
    static ActionResult fail(const std::string& text)    { return {false, text}; }
};

struct MatchStats {
    int totalTurns = 0;
    int cardsPlayed = 0;
    int cardsDrawn = 0;
    long long startTimeMs = 0;
    long long endTimeMs = 0;

    long long durationSeconds() const
    {
        return endTimeMs > startTimeMs ? (endTimeMs - startTimeMs) / 1000 : 0;
    }
};

class GameEngine {
public:
    static const int MIN_PLAYERS = 2;
    static const int MAX_PLAYERS = 4;
    static const int START_HAND_SIZE = 7;
    static const int CLASH_PENALTY = 2;

    GameEngine();

    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    // ---------- Setup ----------
    ActionResult addPlayer(int playerId, const std::string& name, bool isComputer = false);
    ActionResult removePlayer(int playerId);         // in setup, or leaving a match
    void setStackingEnabled(bool enabled) { stackingEnabled_ = enabled; }
    bool stackingEnabled() const { return stackingEnabled_; }
    ActionResult startMatch(unsigned int seed);      // deal and flip the first card
    ActionResult rematch(unsigned int seed);         // same players, scores kept

    // Starts a match with chosen cards instead of a shuffled deck.
    // Used by the unit tests and the offline demo to show a specific rule.
    //   hands[i]  -> cards for the i-th player (in turn order from head)
    //   top       -> first discard card (must not be wild)
    //   drawCards -> draw pile, the LAST card is on top
    ActionResult startScenario(const std::vector<std::vector<Card>>& hands,
                               const Card& top, const std::vector<Card>& drawCards);

    // ---------- Player actions ----------
    // chosenColor is only used for Wild / Wild Draw Four.
    ActionResult playCard(int playerId, int cardId, CardColor chosenColor = CardColor::Wild);
    ActionResult drawCard(int playerId);
    ActionResult passTurn(int playerId);             // only after drawing
    ActionResult callClash(int playerId);

    // ---------- Connection changes (LAN) ----------
    ActionResult disconnectPlayer(int playerId);
    ActionResult reconnectPlayer(int playerId);

    // ---------- Read-only queries for GUI / network ----------
    GamePhase phase() const { return phase_; }
    int currentPlayerId() const;
    bool topCard(Card& out) const { return discardPile_.peek(out); }
    CardColor activeColor() const { return activeColor_; }
    bool isClockwise() const { return players_.isClockwise(); }
    int pendingDraw() const { return pendingDraw_; }
    int drawnCardId() const { return drawnCardId_; }
    int clashPendingPlayerId() const { return clashPendingId_; }
    int winnerId() const { return winnerId_; }
    const MatchStats& stats() const { return stats_; }

    const SinglyLinkedList* handOf(int playerId) const;
    int handCount(int playerId) const;
    std::vector<int> playableCardIds(int playerId) const;   // for greying out cards
    bool canDraw(int playerId) const;
    bool canPass(int playerId) const;

    const CircularLinkedList& players() const { return players_; }
    const CardStack& drawPile() const { return drawPile_; }
    const CardStack& discardPile() const { return discardPile_; }
    const DoublyLinkedList& history() const { return history_; }

    // ---------- LAN views ----------
    // Host side: what 'viewerId' may see. History moves from index
    // 'historyFrom' on are included (0 = the whole history).
    TableView makeView(int viewerId, int historyFrom) const;
    // Client side: turn this engine into a MIRROR of the host's table.
    // A mirror is only for drawing the screen; every action still goes to the host.
    ActionResult applyView(const TableView& view);
    bool isMirror() const { return mirror_; }

    // Replay cursor (moves a pointer only, never changes the records).
    bool replayFirst()    { return history_.replayFirst(); }
    bool replayLast()     { return history_.replayLast(); }
    bool replayNext()     { return history_.replayNext(); }
    bool replayPrevious() { return history_.replayPrevious(); }
    const MoveRecord* replayCurrent() const { return history_.replayCurrent(); }

private:
    CircularLinkedList players_;
    CardStack drawPile_;
    CardStack discardPile_;
    DoublyLinkedList history_;

    GamePhase phase_;
    CardColor activeColor_;
    bool stackingEnabled_;
    int pendingDraw_;        // stacked +2/+4 waiting (stacking mode only)
    int drawnCardId_;        // card drawn this turn, -1 if none
    int clashDeclaredId_;    // player who pressed CLASH before playing
    int clashPendingId_;     // player with 1 card who has not called CLASH
    int winnerId_;
    unsigned int seed_;
    int recycleCount_;
    MatchStats stats_;
    bool mirror_;            // true on a LAN client (table copied from the host)
    int nextHiddenId_;       // ids for face-down placeholder cards in a mirror

    Card hiddenCard();
    std::string hiddenSnapshot(const std::string& snapshot, const std::string& viewerName) const;
    void resetMatchState(unsigned int seed);
    ActionResult checkTurn(int playerId) const;
    bool drawOne(PlayerNode* player, Card& drawn);
    int drawMany(PlayerNode* player, int amount);
    void finishTurn(int steps);              // 1 = next player, 2 = skip one
    void applyClashPenalty(int actingPlayerId);
    void finishMatch(PlayerNode* winner);
    void endIfTooFewPlayers();
    void record(const PlayerNode* player, const std::string& action,
                const std::string& cardInfo);
    std::string snapshot() const;
    std::string playerName(int playerId) const;
};

std::string phaseToString(GamePhase phase);

#endif
