// Card.h
// A single CardClash card. This is plain data (no pointers), so it is safe
// to copy. Every card in a deck has a unique id.

#ifndef CARDCLASH_CARD_H
#define CARDCLASH_CARD_H

#include <string>

enum class CardColor {
    Red,
    Blue,
    Green,
    Yellow,
    Wild   // used by Wild and Wild Draw Four before a colour is chosen
};

enum class CardType {
    Number,
    Skip,
    Reverse,
    DrawTwo,
    Wild,
    WildDrawFour
};

struct Card {
    int id = -1;                      // unique inside one deck
    CardColor color = CardColor::Wild;
    CardType type = CardType::Number;
    int number = -1;                  // 0..9 for Number cards, -1 otherwise

    Card() = default;
    Card(int cardId, CardColor cardColor, CardType cardType, int cardNumber = -1);

    bool isValid() const;            // checks colour/type/number combination
    bool isWild() const;             // Wild or Wild Draw Four
    int points() const;              // score value used at the end of a round
    std::string toString() const;    // e.g. "Red 7", "Blue Skip", "Wild Draw Four"
};

std::string colorToString(CardColor color);
std::string typeToString(CardType type);

#endif
