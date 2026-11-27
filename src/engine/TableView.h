// TableView.h
// What ONE player is allowed to see of a match. Used by LAN play:
//
//   host GameEngine --makeView(viewerId)--> TableView --JSON--> client
//   client GameEngine (mirror) <--applyView(TableView)--
//
// The host never puts another player's cards into a view. Hidden hands are
// sent only as a card COUNT, and the draw pile only as a size.
// Plain C++ (no Qt), so it can be unit-tested together with the engine.

#ifndef CARDCLASH_TABLEVIEW_H
#define CARDCLASH_TABLEVIEW_H

#include <string>
#include <vector>

#include "../datastructures/DoublyLinkedList.h"
#include "../models/Card.h"
#include "../models/Player.h"

struct PlayerView {
    int id = -1;
    std::string name;
    bool isComputer = false;
    bool connected = true;
    int score = 0;
    int handCount = 0;
    bool handVisible = false;     // true only for the viewer (and for everyone after the match)
    std::vector<Card> hand;       // empty when handVisible is false
};

struct TableView {
    int viewerId = -1;
    int phase = 0;                // GamePhase as a number
    std::vector<PlayerView> players;   // turn order, starting at head
    int currentPlayerId = -1;
    bool clockwise = true;
    std::vector<Card> discard;    // bottom ... top (public information)
    int drawCount = 0;            // draw pile size only, never its cards
    int activeColor = 4;          // CardColor as a number
    int pendingDraw = 0;
    int drawnCardId = -1;         // only filled in for the viewer's own turn
    int clashPendingId = -1;
    int winnerId = -1;
    bool stacking = false;
    long long startTimeMs = 0;
    long long endTimeMs = 0;
    int totalTurns = 0;
    int cardsPlayed = 0;
    int cardsDrawn = 0;

    // History is sent in pieces: only the moves the client does not have yet.
    bool historyReset = false;            // true -> client clears its list first
    std::vector<MoveRecord> newHistory;   // snapshots already hide other hands
};

#endif
