// RuleValidator.h
// All card-matching rules in one place. The GUI uses the same functions to
// grey out cards, and the engine uses them again before accepting a move.

#ifndef CARDCLASH_RULEVALIDATOR_H
#define CARDCLASH_RULEVALIDATOR_H

#include "../datastructures/SinglyLinkedList.h"

class RuleValidator {
public:
    // Basic matching: same colour as the active colour, same number,
    // same action symbol, or any wild card.
    static bool matches(const Card& card, const Card& topCard, CardColor activeColor);

    // Wild Draw Four is only allowed when the hand has NO card of the
    // active colour (other wild cards do not count).
    static bool canPlayWildDrawFour(const SinglyLinkedList& hand, CardColor activeColor);

    // Full check used by the engine.
    // pendingDraw > 0 only happens when stacking is enabled: then the player
    // may only answer a Draw Two with a Draw Two (or +4 with +4).
    static bool isPlayable(const Card& card, const SinglyLinkedList& hand,
                           const Card& topCard, CardColor activeColor,
                           int pendingDraw);
};

#endif
