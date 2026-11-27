// DeckManager.h
// Builds the 108-card CardClash deck into a CardStack, shuffles it and
// recycles the discard pile when the draw pile runs out.

#ifndef CARDCLASH_DECKMANAGER_H
#define CARDCLASH_DECKMANAGER_H

#include "../datastructures/CardStack.h"

class DeckManager {
public:
    static const int DECK_SIZE = 108;

    // Clears 'drawPile' and pushes a fresh, unshuffled deck with ids 0..107:
    //   per colour: one 0, two of each 1-9, two Skip, two Reverse, two Draw Two
    //   plus 4 Wild and 4 Wild Draw Four.
    static void buildDeck(CardStack& drawPile);

    // Moves every discarded card except the top one back into the draw pile
    // and shuffles it. Wild cards lose their chosen colour again.
    // Returns the number of cards recycled.
    static int recycleDiscardPile(CardStack& drawPile, CardStack& discardPile,
                                  unsigned int seed);
};

#endif
