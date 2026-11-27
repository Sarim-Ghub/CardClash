// DoublyLinkedList.cpp

#include "DoublyLinkedList.h"

DoublyLinkedList::DoublyLinkedList()
    : head_(nullptr), tail_(nullptr), cursor_(nullptr),
      size_(0), lastMoveId_(0), locked_(false)
{
}

DoublyLinkedList::~DoublyLinkedList()
{
    deleteAllNodes();   // always free memory, even when locked
}

bool DoublyLinkedList::append(const MoveRecord& record)
{
    // Move ids must keep increasing, so a duplicate or older id is rejected.
    if (record.moveId <= lastMoveId_ || record.action.empty()) {
        lastOp_.set("append", "O(1)", record.moveId, false);
        return false;
    }
    HistoryNode* node = new HistoryNode(record);
    if (tail_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        node->prev = tail_;
        tail_->next = node;
        tail_ = node;
    }
    lastMoveId_ = record.moveId;
    size_++;
    lastOp_.set("append", "O(1)", record.moveId, true);
    return true;
}

bool DoublyLinkedList::insertAtBeginning(const MoveRecord& record)
{
    if (locked_ || record.action.empty() || searchById(record.moveId) != nullptr
        || record.moveId <= 0) {
        lastOp_.set("insertAtBeginning", "O(1)", record.moveId, false);
        return false;
    }
    HistoryNode* node = new HistoryNode(record);
    node->next = head_;
    if (head_ != nullptr) {
        head_->prev = node;
    } else {
        tail_ = node;
    }
    head_ = node;
    if (record.moveId > lastMoveId_) {
        lastMoveId_ = record.moveId;
    }
    size_++;
    lastOp_.set("insertAtBeginning", "O(1)", record.moveId, true);
    return true;
}

bool DoublyLinkedList::deleteById(int moveId)
{
    if (locked_) {
        lastOp_.set("deleteById", "O(n)", moveId, false);
        return false;
    }
    HistoryNode* node = head_;
    while (node != nullptr && node->record.moveId != moveId) {
        node = node->next;
    }
    if (node == nullptr) {
        lastOp_.set("deleteById", "O(n)", moveId, false);
        return false;
    }

    // Re-link the neighbours around the node.
    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        head_ = node->next;
    }
    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        tail_ = node->prev;
    }

    // Do not leave the replay cursor pointing at freed memory.
    if (cursor_ == node) {
        cursor_ = (node->next != nullptr) ? node->next : node->prev;
    }

    delete node;
    size_--;
    lastOp_.set("deleteById", "O(n)", moveId, true);
    return true;
}

const MoveRecord* DoublyLinkedList::searchById(int moveId) const
{
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        if (node->record.moveId == moveId) {
            return &node->record;
        }
    }
    return nullptr;
}

std::vector<MoveRecord> DoublyLinkedList::searchByPlayer(int playerId) const
{
    std::vector<MoveRecord> found;
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        if (node->record.playerId == playerId) {
            found.push_back(node->record);
        }
    }
    return found;
}

std::vector<MoveRecord> DoublyLinkedList::searchByAction(const std::string& action) const
{
    std::vector<MoveRecord> found;
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        if (node->record.action == action) {
            found.push_back(node->record);
        }
    }
    return found;
}

bool DoublyLinkedList::updateNote(int moveId, const std::string& note)
{
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        if (node->record.moveId == moveId) {
            node->record.note = note;
            lastOp_.set("updateNote", "O(n)", moveId, true);
            return true;
        }
    }
    lastOp_.set("updateNote", "O(n)", moveId, false);
    return false;
}

std::string DoublyLinkedList::recordToString(const MoveRecord& r)
{
    std::string text = "#" + std::to_string(r.moveId) + " " + r.playerName + " " + r.action;
    if (!r.cardInfo.empty()) {
        text += " " + r.cardInfo;
    }
    return text;
}

std::string DoublyLinkedList::displayForward() const
{
    if (head_ == nullptr) {
        return "(no moves)";
    }
    std::string text = "NULL <- ";
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        text += "[" + recordToString(node->record) + "]";
        text += (node->next != nullptr) ? " <-> " : " -> NULL";
    }
    return text;
}

std::string DoublyLinkedList::displayBackward() const
{
    if (tail_ == nullptr) {
        return "(no moves)";
    }
    std::string text = "NULL <- ";
    for (HistoryNode* node = tail_; node != nullptr; node = node->prev) {
        text += "[" + recordToString(node->record) + "]";
        text += (node->prev != nullptr) ? " <-> " : " -> NULL";
    }
    return text;
}

std::vector<MoveRecord> DoublyLinkedList::toVectorForward() const
{
    std::vector<MoveRecord> records;
    for (HistoryNode* node = head_; node != nullptr; node = node->next) {
        records.push_back(node->record);
    }
    return records;
}

std::vector<MoveRecord> DoublyLinkedList::toVectorBackward() const
{
    std::vector<MoveRecord> records;
    for (HistoryNode* node = tail_; node != nullptr; node = node->prev) {
        records.push_back(node->record);
    }
    return records;
}

bool DoublyLinkedList::replayFirst()
{
    cursor_ = head_;
    lastOp_.set("replayFirst", "O(1)", cursor_ ? cursor_->record.moveId : -1, cursor_ != nullptr);
    return cursor_ != nullptr;
}

bool DoublyLinkedList::replayLast()
{
    cursor_ = tail_;
    lastOp_.set("replayLast", "O(1)", cursor_ ? cursor_->record.moveId : -1, cursor_ != nullptr);
    return cursor_ != nullptr;
}

bool DoublyLinkedList::replayNext()
{
    if (cursor_ == nullptr || cursor_->next == nullptr) {
        lastOp_.set("replayNext", "O(1)", -1, false);
        return false;      // already at the end (cursor stays where it is)
    }
    cursor_ = cursor_->next;
    lastOp_.set("replayNext", "O(1)", cursor_->record.moveId, true);
    return true;
}

bool DoublyLinkedList::replayPrevious()
{
    if (cursor_ == nullptr || cursor_->prev == nullptr) {
        lastOp_.set("replayPrevious", "O(1)", -1, false);
        return false;      // already at the start
    }
    cursor_ = cursor_->prev;
    lastOp_.set("replayPrevious", "O(1)", cursor_->record.moveId, true);
    return true;
}

const MoveRecord* DoublyLinkedList::replayCurrent() const
{
    return cursor_ ? &cursor_->record : nullptr;
}

bool DoublyLinkedList::clear()
{
    if (locked_) {
        lastOp_.set("clear", "O(n)", -1, false);
        return false;
    }
    deleteAllNodes();
    lastOp_.set("clear", "O(n)", -1, true);
    return true;
}

void DoublyLinkedList::deleteAllNodes()
{
    HistoryNode* node = head_;
    while (node != nullptr) {
        HistoryNode* nextNode = node->next;
        delete node;
        node = nextNode;
    }
    head_ = nullptr;
    tail_ = nullptr;
    cursor_ = nullptr;
    size_ = 0;
    lastMoveId_ = 0;
}
