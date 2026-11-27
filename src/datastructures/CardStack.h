// CardStack.h
// Linked-list based stack (LIFO) used for the DRAW PILE and the DISCARD PILE.
//
//   top -> [Blue 3] -> [Red Skip] -> [Green 9] -> nullptr
//
// push and pop only touch the top node, so both are O(1).

#ifndef CARDCLASH_CARDSTACK_H
#define CARDCLASH_CARDSTACK_H

#include <string>
#include <vector>

#include "../models/Card.h"
#include "OperationInfo.h"

struct StackNode {
    Card card;
    StackNode* below;    // the node under this one

    explicit StackNode(const Card& c) : card(c), below(nullptr) {}
};

class CardStack {
public:
    explicit CardStack(const std::string& name = "stack");
    ~CardStack();

    CardStack(const CardStack&) = delete;
    CardStack& operator=(const CardStack&) = delete;

    bool push(const Card& card);       // O(1), rejects invalid cards
    bool pop(Card& out);               // O(1), false on underflow (empty)
    bool peek(Card& out) const;        // O(1), false when empty
    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return size_; }
    void clear();                      // O(n)

    bool contains(int cardId) const;   // O(n), used for duplicate checks
    // Randomly reorders the cards (Fisher-Yates). Same seed = same order,
    // which makes the sample match and the tests deterministic.
    void shuffle(unsigned int seed);   // O(n)

    std::string display() const;       // "TOP [Blue 3] [Red Skip] BOTTOM"
    std::vector<Card> toVectorTopFirst() const;
    const std::string& name() const { return name_; }

    const StackNode* top() const { return top_; }
    const OperationInfo& lastOperation() const { return lastOp_; }

private:
    StackNode* top_;
    int size_;
    std::string name_;
    OperationInfo lastOp_;
};

#endif
