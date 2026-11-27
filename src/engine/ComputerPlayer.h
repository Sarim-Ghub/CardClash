// ComputerPlayer.h
// Rule-based computer opponents (no AI library, just simple rules).
//
//   Easy   - plays the FIRST valid card in its hand (head of the linked list).
//            Wild colour: the colour it holds most of. Sometimes forgets CLASH.
//   Normal - thinks a little:
//            1. If the next player is the leader (fewest cards) or close to
//               winning, it uses Skip / Reverse / Draw Two on them first.
//            2. Otherwise it keeps the current colour with a number card.
//            3. It keeps Wild cards for when nothing else fits.
//            4. Among equal choices it plays the card worth the most points.
//            Always remembers to call CLASH.
//
// Uses only the engine's public, read-only queries, exactly like a human.

#ifndef CARDCLASH_COMPUTERPLAYER_H
#define CARDCLASH_COMPUTERPLAYER_H

#include <algorithm>
#include <vector>

#include "GameEngine.h"

enum class BotLevel { Easy = 0, Normal = 1 };

class ComputerPlayer {
public:
    // Plays (or draws / passes) once for the current player.
    // 'turnNumber' only makes Easy's forgetfulness repeatable in tests.
    static ActionResult playTurn(GameEngine& engine, BotLevel level, int turnNumber = 0);

    // The card the bot would play now (-1 = none). 'color' gets the colour
    // for a wild card. Public so the tests can check each rule.
    static int chooseCard(const GameEngine& engine, int playerId, BotLevel level, CardColor& color);

    static CardColor favouriteColor(const SinglyLinkedList& hand);
};

#endif
