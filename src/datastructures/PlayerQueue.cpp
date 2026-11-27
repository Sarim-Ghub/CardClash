// PlayerQueue.cpp

#include "PlayerQueue.h"

PlayerQueue::PlayerQueue()
    : front_(nullptr), rear_(nullptr), size_(0)
{
}

PlayerQueue::~PlayerQueue()
{
    clear();
}

bool PlayerQueue::enqueue(const WaitingPlayer& player)
{
    bool nameEmpty = player.name.find_first_not_of(" \t") == std::string::npos;
    if (player.playerId < 0 || nameEmpty || contains(player.playerId)) {
        lastOp_.set("enqueue", "O(n)", player.playerId, false);
        return false;
    }
    QueueNode* node = new QueueNode(player);
    if (rear_ == nullptr) {
        front_ = node;
        rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    size_++;
    lastOp_.set("enqueue", "O(n)", player.playerId, true);
    return true;
}

bool PlayerQueue::dequeue(WaitingPlayer& out)
{
    if (front_ == nullptr) {             // queue underflow
        lastOp_.set("dequeue", "O(1)", -1, false);
        return false;
    }
    QueueNode* oldFront = front_;
    out = oldFront->data;
    front_ = oldFront->next;
    if (front_ == nullptr) {
        rear_ = nullptr;                 // queue became empty
    }
    delete oldFront;
    size_--;
    lastOp_.set("dequeue", "O(1)", out.playerId, true);
    return true;
}

bool PlayerQueue::front(WaitingPlayer& out) const
{
    if (front_ == nullptr) {
        return false;
    }
    out = front_->data;
    return true;
}

bool PlayerQueue::rear(WaitingPlayer& out) const
{
    if (rear_ == nullptr) {
        return false;
    }
    out = rear_->data;
    return true;
}

void PlayerQueue::clear()
{
    while (front_ != nullptr) {
        QueueNode* nextNode = front_->next;
        delete front_;
        front_ = nextNode;
    }
    rear_ = nullptr;
    size_ = 0;
    lastOp_.set("clear", "O(n)", -1, true);
}

bool PlayerQueue::contains(int playerId) const
{
    for (QueueNode* node = front_; node != nullptr; node = node->next) {
        if (node->data.playerId == playerId) {
            return true;
        }
    }
    return false;
}

bool PlayerQueue::removeById(int playerId)
{
    QueueNode* previous = nullptr;
    QueueNode* node = front_;
    while (node != nullptr && node->data.playerId != playerId) {
        previous = node;
        node = node->next;
    }
    if (node == nullptr) {
        lastOp_.set("removeById", "O(n)", playerId, false);
        return false;
    }
    if (previous == nullptr) {
        front_ = node->next;
    } else {
        previous->next = node->next;
    }
    if (node == rear_) {
        rear_ = previous;
    }
    delete node;
    size_--;
    lastOp_.set("removeById", "O(n)", playerId, true);
    return true;
}

std::string PlayerQueue::display() const
{
    if (front_ == nullptr) {
        return "(queue empty)";
    }
    std::string text = "FRONT ";
    for (QueueNode* node = front_; node != nullptr; node = node->next) {
        text += "[" + node->data.name + "] ";
    }
    text += "REAR";
    return text;
}

std::vector<WaitingPlayer> PlayerQueue::toVector() const
{
    std::vector<WaitingPlayer> players;
    for (QueueNode* node = front_; node != nullptr; node = node->next) {
        players.push_back(node->data);
    }
    return players;
}
