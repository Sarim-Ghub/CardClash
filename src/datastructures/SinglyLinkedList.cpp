// SinglyLinkedList.cpp

#include "SinglyLinkedList.h"

SinglyLinkedList::SinglyLinkedList()
    : head_(nullptr), tail_(nullptr), size_(0)
{
}

SinglyLinkedList::~SinglyLinkedList()
{
    clear();
}

bool SinglyLinkedList::canInsert(const Card& card) const
{
    return card.isValid() && !contains(card.id);
}

bool SinglyLinkedList::insertAtBeginning(const Card& card)
{
    if (!canInsert(card)) {
        lastOp_.set("insertAtBeginning", "O(1)", card.id, false);
        return false;
    }
    CardNode* node = new CardNode(card);
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) {      // list was empty
        tail_ = node;
    }
    size_++;
    lastOp_.set("insertAtBeginning", "O(1)", card.id, true);
    return true;
}

bool SinglyLinkedList::insertAtEnd(const Card& card)
{
    if (!canInsert(card)) {
        lastOp_.set("insertAtEnd", "O(1)", card.id, false);
        return false;
    }
    CardNode* node = new CardNode(card);
    if (head_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    size_++;
    lastOp_.set("insertAtEnd", "O(1)", card.id, true);
    return true;
}

bool SinglyLinkedList::insertAtPosition(const Card& card, int position)
{
    if (position < 0 || position > size_ || !canInsert(card)) {
        lastOp_.set("insertAtPosition", "O(n)", card.id, false);
        return false;
    }
    if (position == 0) {
        bool ok = insertAtBeginning(card);
        lastOp_.set("insertAtPosition", "O(n)", card.id, ok);
        return ok;
    }
    if (position == size_) {
        bool ok = insertAtEnd(card);
        lastOp_.set("insertAtPosition", "O(n)", card.id, ok);
        return ok;
    }

    // Walk to the node just before the wanted position.
    CardNode* previous = head_;
    for (int i = 0; i < position - 1; i++) {
        previous = previous->next;
    }
    CardNode* node = new CardNode(card);
    node->next = previous->next;
    previous->next = node;
    size_++;
    lastOp_.set("insertAtPosition", "O(n)", card.id, true);
    return true;
}

bool SinglyLinkedList::deleteById(int cardId, Card& removed)
{
    CardNode* previous = nullptr;
    CardNode* current = head_;

    while (current != nullptr && current->card.id != cardId) {
        previous = current;
        current = current->next;
    }

    if (current == nullptr) {    // empty list or id not found
        lastOp_.set("deleteById", "O(n)", cardId, false);
        return false;
    }

    // Unlink the node.
    if (previous == nullptr) {
        head_ = current->next;           // deleting the head
    } else {
        previous->next = current->next;
    }
    if (current == tail_) {
        tail_ = previous;                // deleting the tail
    }

    removed = current->card;
    delete current;
    size_--;
    lastOp_.set("deleteById", "O(n)", cardId, true);
    return true;
}

bool SinglyLinkedList::deleteById(int cardId)
{
    Card ignored;
    return deleteById(cardId, ignored);
}

const Card* SinglyLinkedList::searchById(int cardId) const
{
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        if (node->card.id == cardId) {
            return &node->card;
        }
    }
    return nullptr;
}

std::vector<Card> SinglyLinkedList::searchByColor(CardColor color) const
{
    std::vector<Card> found;
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        if (node->card.color == color) {
            found.push_back(node->card);
        }
    }
    return found;
}

std::vector<Card> SinglyLinkedList::searchByType(CardType type) const
{
    std::vector<Card> found;
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        if (node->card.type == type) {
            found.push_back(node->card);
        }
    }
    return found;
}

bool SinglyLinkedList::contains(int cardId) const
{
    return searchById(cardId) != nullptr;
}

bool SinglyLinkedList::updateCard(int cardId, const Card& newData)
{
    if (newData.id != cardId || !newData.isValid()) {
        lastOp_.set("updateCard", "O(n)", cardId, false);
        return false;
    }
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        if (node->card.id == cardId) {
            node->card = newData;
            lastOp_.set("updateCard", "O(n)", cardId, true);
            return true;
        }
    }
    lastOp_.set("updateCard", "O(n)", cardId, false);   // missing record
    return false;
}

std::string SinglyLinkedList::display() const
{
    if (head_ == nullptr) {
        return "(empty hand)";
    }
    std::string text;
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        text += "[" + node->card.toString() + "] -> ";
    }
    text += "NULL";
    return text;
}

int SinglyLinkedList::count() const
{
    return size_;
}

int SinglyLinkedList::countByTraversal() const
{
    int total = 0;
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        total++;
    }
    return total;
}

bool SinglyLinkedList::isEmpty() const
{
    return head_ == nullptr;
}

bool SinglyLinkedList::cardAt(int position, Card& out) const
{
    if (position < 0 || position >= size_) {
        return false;
    }
    CardNode* node = head_;
    for (int i = 0; i < position; i++) {
        node = node->next;
    }
    out = node->card;
    return true;
}

std::vector<Card> SinglyLinkedList::toVector() const
{
    std::vector<Card> cards;
    for (CardNode* node = head_; node != nullptr; node = node->next) {
        cards.push_back(node->card);
    }
    return cards;
}

void SinglyLinkedList::clear()
{
    CardNode* current = head_;
    while (current != nullptr) {
        CardNode* nextNode = current->next;  // save before deleting
        delete current;
        current = nextNode;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
    lastOp_.set("clear", "O(n)", -1, true);
}
