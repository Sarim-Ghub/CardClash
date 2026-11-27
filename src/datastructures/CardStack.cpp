// CardStack.cpp

#include "CardStack.h"

#include <random>

CardStack::CardStack(const std::string& name)
    : top_(nullptr), size_(0), name_(name)
{
}

CardStack::~CardStack()
{
    clear();
}

bool CardStack::push(const Card& card)
{
    if (!card.isValid()) {
        lastOp_.set("push", "O(1)", card.id, false);
        return false;
    }
    StackNode* node = new StackNode(card);
    node->below = top_;
    top_ = node;
    size_++;
    lastOp_.set("push", "O(1)", card.id, true);
    return true;
}

bool CardStack::pop(Card& out)
{
    if (top_ == nullptr) {               // stack underflow
        lastOp_.set("pop", "O(1)", -1, false);
        return false;
    }
    StackNode* oldTop = top_;
    out = oldTop->card;
    top_ = oldTop->below;
    delete oldTop;
    size_--;
    lastOp_.set("pop", "O(1)", out.id, true);
    return true;
}

bool CardStack::peek(Card& out) const
{
    if (top_ == nullptr) {
        return false;
    }
    out = top_->card;
    return true;
}

void CardStack::clear()
{
    while (top_ != nullptr) {
        StackNode* below = top_->below;
        delete top_;
        top_ = below;
    }
    size_ = 0;
    lastOp_.set("clear", "O(n)", -1, true);
}

bool CardStack::contains(int cardId) const
{
    for (StackNode* node = top_; node != nullptr; node = node->below) {
        if (node->card.id == cardId) {
            return true;
        }
    }
    return false;
}

void CardStack::shuffle(unsigned int seed)
{
    if (size_ < 2) {
        lastOp_.set("shuffle", "O(n)", -1, true);
        return;
    }

    // 1. Copy the cards into a temporary dynamic array.
    int count = size_;
    Card* cards = new Card[count];
    int index = 0;
    for (StackNode* node = top_; node != nullptr; node = node->below) {
        cards[index++] = node->card;
    }

    // 2. Fisher-Yates shuffle: swap each position with a random earlier one.
    std::mt19937 generator(seed);
    for (int i = count - 1; i > 0; i--) {
        std::uniform_int_distribution<int> pick(0, i);
        int j = pick(generator);
        Card temp = cards[i];
        cards[i] = cards[j];
        cards[j] = temp;
    }

    // 3. Write the shuffled cards back into the existing nodes.
    index = 0;
    for (StackNode* node = top_; node != nullptr; node = node->below) {
        node->card = cards[index++];
    }

    delete[] cards;
    lastOp_.set("shuffle", "O(n)", -1, true);
}

std::string CardStack::display() const
{
    if (top_ == nullptr) {
        return "(empty " + name_ + ")";
    }
    std::string text = "TOP ";
    for (StackNode* node = top_; node != nullptr; node = node->below) {
        text += "[" + node->card.toString() + "] ";
    }
    text += "BOTTOM";
    return text;
}

std::vector<Card> CardStack::toVectorTopFirst() const
{
    std::vector<Card> cards;
    for (StackNode* node = top_; node != nullptr; node = node->below) {
        cards.push_back(node->card);
    }
    return cards;
}
