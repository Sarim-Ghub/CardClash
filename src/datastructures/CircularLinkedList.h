// CircularLinkedList.h
// Circular linked list used for PLAYER ROTATION (whose turn it is).
//
//        +-> [Ali] -> [Sara] -> [Hamza] -> [Zoya] --+
//        |    ^head                         ^tail    |
//        +-------------------------------------------+
//
// The last node (tail) always points back to the first node (head).
// Turns move by following pointers, never by array index or modulo.
//   - Clockwise:          current = current->next
//   - Counter-clockwise:  current = predecessor(current)   (found by walking)

#ifndef CARDCLASH_CIRCULARLINKEDLIST_H
#define CARDCLASH_CIRCULARLINKEDLIST_H

#include <string>
#include <vector>

#include "../models/Player.h"
#include "OperationInfo.h"
#include "SinglyLinkedList.h"

struct PlayerNode {
    Player player;
    SinglyLinkedList* hand;   // owned by this node, deleted in destructor
    PlayerNode* next;

    explicit PlayerNode(const Player& p)
        : player(p), hand(new SinglyLinkedList()), next(nullptr) {}
    ~PlayerNode() { delete hand; }

    PlayerNode(const PlayerNode&) = delete;
    PlayerNode& operator=(const PlayerNode&) = delete;
};

class CircularLinkedList {
public:
    explicit CircularLinkedList(int maxPlayers = 4);
    ~CircularLinkedList();

    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    // ---- Add / remove ----
    // Rejects empty names, duplicate ids, duplicate names and a full table.
    bool addPlayer(const Player& player);            // O(n) (duplicate check)
    bool removePlayer(int playerId);                 // O(n)

    // ---- Search / update / display ----
    PlayerNode* searchPlayer(int playerId);          // O(n), nullptr if missing
    const PlayerNode* searchPlayer(int playerId) const;
    bool updatePlayer(int playerId, const std::string& newName, int newScore); // O(n)
    bool setStatus(int playerId, PlayerStatus status);  // disconnect / reconnect
    std::string display() const;
    std::vector<Player> toVector() const;            // snapshot starting at head

    // ---- Turn rotation ----
    PlayerNode* getCurrent() const { return current_; }
    bool setCurrent(int playerId);                   // O(n)
    PlayerNode* moveToNext();                        // O(1) clockwise, O(n) reverse
    PlayerNode* skipNext();                          // moves two active players on
    PlayerNode* peekNext() const;                    // next player, without moving
    void reverseDirection();                         // O(1) flag change
    bool isClockwise() const { return clockwise_; }

    // ---- Information ----
    int size() const { return size_; }
    int activeCount() const;
    int maxPlayers() const { return maxPlayers_; }
    bool isEmpty() const { return head_ == nullptr; }
    bool isFull() const { return size_ >= maxPlayers_; }
    bool checkIntegrity() const;                     // tail->next == head, etc.
    void clear();

    const PlayerNode* head() const { return head_; }
    const PlayerNode* tail() const { return tail_; }
    const OperationInfo& lastOperation() const { return lastOp_; }

private:
    PlayerNode* head_;
    PlayerNode* tail_;
    PlayerNode* current_;
    int size_;
    int maxPlayers_;
    bool clockwise_;
    OperationInfo lastOp_;

    PlayerNode* findPredecessor(const PlayerNode* node) const;  // O(n)
    PlayerNode* stepOnce(PlayerNode* from) const;               // one step in direction
    PlayerNode* nextActiveFrom(PlayerNode* from) const;         // skips disconnected
    bool nameTaken(const std::string& name, int ignoreId) const;
};

#endif
