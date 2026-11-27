// SampleMatch.h
// A deterministic demo match: four sample players and a fixed seed, so the
// same game is played every time (useful for the viva and for tests).
// Each player uses a simple strategy: play the first valid card, otherwise
// draw; wild cards choose the colour the player holds most of.

#ifndef CARDCLASH_SAMPLEMATCH_H
#define CARDCLASH_SAMPLEMATCH_H

#include "GameEngine.h"

class SampleMatch {
public:
    static const unsigned int DEFAULT_SEED = 2026;

    // Adds Ali, Sara, Hamza and Zoya (ids 1-4) to an empty engine.
    static bool addSamplePlayers(GameEngine& engine);

    // Plays one turn for the current player using the simple strategy.
    // Also calls CLASH correctly when the player is down to two cards.
    static ActionResult playOneTurn(GameEngine& engine);

    // Plays until someone wins or maxActions is reached.
    // Returns the number of actions taken.
    static int playToEnd(GameEngine& engine, int maxActions = 2000);

    // Most common real colour in a hand (Red if the hand has only wild cards).
    static CardColor favouriteColor(const SinglyLinkedList& hand);
};

#endif
