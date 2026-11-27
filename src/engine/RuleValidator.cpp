// RuleValidator.cpp

#include "RuleValidator.h"

bool RuleValidator::matches(const Card& card, const Card& topCard, CardColor activeColor)
{
    if (card.isWild()) {
        return true;
    }
    if (card.color == activeColor) {
        return true;
    }
    if (card.type == CardType::Number && topCard.type == CardType::Number) {
        return card.number == topCard.number;
    }
    // Same action symbol, e.g. a Blue Skip on a Red Skip.
    return card.type != CardType::Number && card.type == topCard.type;
}

bool RuleValidator::canPlayWildDrawFour(const SinglyLinkedList& hand, CardColor activeColor)
{
    // Wild cards in a hand always have colour Wild, so they are not counted.
    return hand.searchByColor(activeColor).empty();
}

bool RuleValidator::isPlayable(const Card& card, const SinglyLinkedList& hand,
                               const Card& topCard, CardColor activeColor,
                               int pendingDraw)
{
    if (pendingDraw > 0) {
        // Stacking: only the same draw card may be played on top.
        return card.type == topCard.type
            && (card.type == CardType::DrawTwo || card.type == CardType::WildDrawFour);
    }
    if (!matches(card, topCard, activeColor)) {
        return false;
    }
    if (card.type == CardType::WildDrawFour) {
        return canPlayWildDrawFour(hand, activeColor);
    }
    return true;
}
