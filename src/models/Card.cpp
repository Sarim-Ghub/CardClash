// Card.cpp

#include "Card.h"

Card::Card(int cardId, CardColor cardColor, CardType cardType, int cardNumber)
    : id(cardId), color(cardColor), type(cardType), number(cardNumber)
{
}

bool Card::isValid() const
{
    if (id < 0) {
        return false;
    }
    if (type == CardType::Number) {
        return color != CardColor::Wild && number >= 0 && number <= 9;
    }
    if (isWild()) {
        // A wild card may carry a chosen colour after it is played,
        // so any colour is allowed here.
        return number == -1;
    }
    // Skip, Reverse and Draw Two must have a real colour.
    return color != CardColor::Wild && number == -1;
}

bool Card::isWild() const
{
    return type == CardType::Wild || type == CardType::WildDrawFour;
}

int Card::points() const
{
    switch (type) {
    case CardType::Number:       return number;
    case CardType::Skip:
    case CardType::Reverse:
    case CardType::DrawTwo:      return 20;
    case CardType::Wild:
    case CardType::WildDrawFour: return 50;
    }
    return 0;
}

std::string Card::toString() const
{
    if (type == CardType::Wild || type == CardType::WildDrawFour) {
        std::string text = typeToString(type);
        if (color != CardColor::Wild) {
            text += " (" + colorToString(color) + ")";   // chosen colour
        }
        return text;
    }
    if (type == CardType::Number) {
        return colorToString(color) + " " + std::to_string(number);
    }
    return colorToString(color) + " " + typeToString(type);
}

std::string colorToString(CardColor color)
{
    switch (color) {
    case CardColor::Red:    return "Red";
    case CardColor::Blue:   return "Blue";
    case CardColor::Green:  return "Green";
    case CardColor::Yellow: return "Yellow";
    case CardColor::Wild:   return "Wild";
    }
    return "Unknown";
}

std::string typeToString(CardType type)
{
    switch (type) {
    case CardType::Number:       return "Number";
    case CardType::Skip:         return "Skip";
    case CardType::Reverse:      return "Reverse";
    case CardType::DrawTwo:      return "Draw Two";
    case CardType::Wild:         return "Wild";
    case CardType::WildDrawFour: return "Wild Draw Four";
    }
    return "Unknown";
}
