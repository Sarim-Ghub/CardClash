// DeckManager.cpp

#include "DeckManager.h"

void DeckManager::buildDeck(CardStack& drawPile)
{
    drawPile.clear();
    int nextId = 0;
    const CardColor colors[4] = {CardColor::Red, CardColor::Blue,
                                 CardColor::Green, CardColor::Yellow};

    for (CardColor color : colors) {
        drawPile.push(Card(nextId++, color, CardType::Number, 0));    // one zero
        for (int number = 1; number <= 9; number++) {                  // two of 1..9
            drawPile.push(Card(nextId++, color, CardType::Number, number));
            drawPile.push(Card(nextId++, color, CardType::Number, number));
        }
        for (int copy = 0; copy < 2; copy++) {                         // two of each action
            drawPile.push(Card(nextId++, color, CardType::Skip));
            drawPile.push(Card(nextId++, color, CardType::Reverse));
            drawPile.push(Card(nextId++, color, CardType::DrawTwo));
        }
    }
    for (int copy = 0; copy < 4; copy++) {
        drawPile.push(Card(nextId++, CardColor::Wild, CardType::Wild));
        drawPile.push(Card(nextId++, CardColor::Wild, CardType::WildDrawFour));
    }
}

int DeckManager::recycleDiscardPile(CardStack& drawPile, CardStack& discardPile,
                                    unsigned int seed)
{
    Card top;
    if (!discardPile.pop(top)) {
        return 0;                       // nothing to recycle
    }

    int moved = 0;
    Card card;
    while (discardPile.pop(card)) {
        if (card.isWild()) {
            card.color = CardColor::Wild;   // forget the chosen colour
        }
        drawPile.push(card);
        moved++;
    }
    discardPile.push(top);              // the current top discard stays
    drawPile.shuffle(seed);
    return moved;
}
