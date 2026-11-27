// PlayerQueue.h
// Linked-list based FIFO queue of players WAITING to join a game room.
//
//   front -> [Ali] -> [Sara] -> [Hamza] -> nullptr
//                                 ^ rear
//
// enqueue adds at the rear, dequeue removes from the front. Both are O(1).

#ifndef CARDCLASH_PLAYERQUEUE_H
#define CARDCLASH_PLAYERQUEUE_H

#include <string>
#include <vector>

#include "OperationInfo.h"

struct WaitingPlayer {
    int playerId = -1;
    std::string name;
    std::string roomCode;     // room the player wants to join
};

struct QueueNode {
    WaitingPlayer data;
    QueueNode* next;

    explicit QueueNode(const WaitingPlayer& w) : data(w), next(nullptr) {}
};

class PlayerQueue {
public:
    PlayerQueue();
    ~PlayerQueue();

    PlayerQueue(const PlayerQueue&) = delete;
    PlayerQueue& operator=(const PlayerQueue&) = delete;

    bool enqueue(const WaitingPlayer& player);  // O(n) duplicate check + O(1) link
    bool dequeue(WaitingPlayer& out);           // O(1), false on underflow
    bool front(WaitingPlayer& out) const;       // O(1)
    bool rear(WaitingPlayer& out) const;        // O(1)
    bool isEmpty() const { return front_ == nullptr; }
    int size() const { return size_; }
    void clear();                               // O(n)

    bool contains(int playerId) const;          // O(n)
    bool removeById(int playerId);              // O(n), player left the queue
    std::string display() const;
    std::vector<WaitingPlayer> toVector() const;

    const QueueNode* frontNode() const { return front_; }
    const QueueNode* rearNode() const { return rear_; }
    const OperationInfo& lastOperation() const { return lastOp_; }

private:
    QueueNode* front_;
    QueueNode* rear_;
    int size_;
    OperationInfo lastOp_;
};

#endif
