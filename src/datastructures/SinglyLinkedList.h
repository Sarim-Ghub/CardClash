// SinglyLinkedList.h
// Singly linked list used for every player's HAND of cards.
//
//   head -> [Red 7] -> [Blue Skip] -> [Wild] -> nullptr
//                                        ^ tail
//
// Drawing a card inserts a new CardNode (new), playing a card deletes
// the CardNode (delete). The list owns all of its nodes.

#ifndef CARDCLASH_SINGLYLINKEDLIST_H
#define CARDCLASH_SINGLYLINKEDLIST_H

#include <string>
#include <vector>

#include "../models/Card.h"
#include "OperationInfo.h"

struct CardNode {
    Card card;
    CardNode* next;

    explicit CardNode(const Card& c) : card(c), next(nullptr) {}
};

class SinglyLinkedList {
public:
    SinglyLinkedList();
    ~SinglyLinkedList();

    // Copying would make two lists share the same nodes (shallow copy),
    // which leads to double delete. So copying is disabled.
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    // ---- Insertion (all reject invalid cards and duplicate ids) ----
    bool insertAtBeginning(const Card& card);              // O(1)
    bool insertAtEnd(const Card& card);                    // O(1) with tail
    bool insertAtPosition(const Card& card, int position); // O(n), 0 = front

    // ---- Deletion ----
    // Removes the node with this id. The removed card is copied into
    // 'removed' so the caller can put it on the discard pile.
    bool deleteById(int cardId, Card& removed);            // O(n)
    bool deleteById(int cardId);                           // O(n)

    // ---- Searching ----
    const Card* searchById(int cardId) const;              // O(n), nullptr if missing
    std::vector<Card> searchByColor(CardColor color) const;// O(n)
    std::vector<Card> searchByType(CardType type) const;   // O(n)
    bool contains(int cardId) const;                       // O(n)

    // ---- Update ----
    // Replaces the data of an existing card. The id cannot change and the
    // new data must be a valid card. Used e.g. to set a wild card's colour.
    bool updateCard(int cardId, const Card& newData);      // O(n)

    // ---- Display / information ----
    std::string display() const;      // "[Red 7] -> [Blue Skip] -> NULL"
    int count() const;                // O(1), kept in a counter
    int countByTraversal() const;     // O(n), walks the nodes (used by tests)
    bool isEmpty() const;             // O(1)
    bool cardAt(int position, Card& out) const; // O(n)
    std::vector<Card> toVector() const;          // snapshot for the GUI

    // ---- Cleanup ----
    void clear();                     // O(n), deletes every node

    // Read-only access for the Data Structure Inspector.
    const CardNode* head() const { return head_; }
    const CardNode* tail() const { return tail_; }
    const OperationInfo& lastOperation() const { return lastOp_; }

private:
    CardNode* head_;
    CardNode* tail_;
    int size_;
    OperationInfo lastOp_;

    bool canInsert(const Card& card) const;
};

#endif
