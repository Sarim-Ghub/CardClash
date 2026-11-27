// CircularLinkedList.cpp

#include "CircularLinkedList.h"

namespace {
// True if the name has at least one non-space character.
bool hasText(const std::string& name)
{
    for (char c : name) {
        if (c != ' ' && c != '\t') {
            return true;
        }
    }
    return false;
}
}

CircularLinkedList::CircularLinkedList(int maxPlayers)
    : head_(nullptr), tail_(nullptr), current_(nullptr),
      size_(0), maxPlayers_(maxPlayers), clockwise_(true)
{
}

CircularLinkedList::~CircularLinkedList()
{
    clear();
}

bool CircularLinkedList::nameTaken(const std::string& name, int ignoreId) const
{
    const PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {          // bounded loop: never infinite
        if (node->player.id != ignoreId && node->player.name == name) {
            return true;
        }
        node = node->next;
    }
    return false;
}

bool CircularLinkedList::addPlayer(const Player& player)
{
    if (isFull() || player.id < 0 || !hasText(player.name)
        || searchPlayer(player.id) != nullptr || nameTaken(player.name, -1)) {
        lastOp_.set("addPlayer", "O(n)", player.id, false);
        return false;
    }

    PlayerNode* node = new PlayerNode(player);
    if (head_ == nullptr) {
        head_ = node;
        tail_ = node;
        node->next = node;          // a single node points to itself
        current_ = node;
    } else {
        tail_->next = node;         // old last -> new node
        node->next = head_;         // new node -> first (keeps the circle)
        tail_ = node;
    }
    size_++;
    lastOp_.set("addPlayer", "O(n)", player.id, true);
    return true;
}

bool CircularLinkedList::removePlayer(int playerId)
{
    if (head_ == nullptr) {
        lastOp_.set("removePlayer", "O(n)", playerId, false);
        return false;
    }

    // Find the node and the node before it, starting from tail.
    PlayerNode* previous = tail_;
    PlayerNode* node = head_;
    bool found = false;
    for (int i = 0; i < size_; i++) {
        if (node->player.id == playerId) {
            found = true;
            break;
        }
        previous = node;
        node = node->next;
    }
    if (!found) {
        lastOp_.set("removePlayer", "O(n)", playerId, false);
        return false;
    }

    if (size_ == 1) {               // removing the only player
        head_ = nullptr;
        tail_ = nullptr;
        current_ = nullptr;
    } else {
        // If the current player leaves, the turn passes to the player that
        // would have played next in the current direction.
        if (current_ == node) {
            current_ = clockwise_ ? node->next : previous;
        }
        previous->next = node->next;  // bypass the node
        if (node == head_) {
            head_ = node->next;
        }
        if (node == tail_) {
            tail_ = previous;
        }
    }

    delete node;                    // also deletes the player's hand
    size_--;
    lastOp_.set("removePlayer", "O(n)", playerId, true);
    return true;
}

PlayerNode* CircularLinkedList::searchPlayer(int playerId)
{
    PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {
        if (node->player.id == playerId) {
            return node;
        }
        node = node->next;
    }
    return nullptr;
}

const PlayerNode* CircularLinkedList::searchPlayer(int playerId) const
{
    const PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {
        if (node->player.id == playerId) {
            return node;
        }
        node = node->next;
    }
    return nullptr;
}

bool CircularLinkedList::updatePlayer(int playerId, const std::string& newName, int newScore)
{
    PlayerNode* node = searchPlayer(playerId);
    if (node == nullptr || !hasText(newName) || newScore < 0
        || nameTaken(newName, playerId)) {
        lastOp_.set("updatePlayer", "O(n)", playerId, false);
        return false;
    }
    node->player.name = newName;
    node->player.score = newScore;
    lastOp_.set("updatePlayer", "O(n)", playerId, true);
    return true;
}

bool CircularLinkedList::setStatus(int playerId, PlayerStatus status)
{
    PlayerNode* node = searchPlayer(playerId);
    if (node == nullptr) {
        lastOp_.set("setStatus", "O(n)", playerId, false);
        return false;
    }
    node->player.status = status;
    lastOp_.set("setStatus", "O(n)", playerId, true);
    return true;
}

std::string CircularLinkedList::display() const
{
    if (head_ == nullptr) {
        return "(no players)";
    }
    std::string text;
    const PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {
        text += "[" + node->player.name;
        if (node == current_) {
            text += " *";                         // * marks current player
        }
        if (node->player.status == PlayerStatus::Disconnected) {
            text += " (offline)";
        }
        text += "] -> ";
        node = node->next;
    }
    text += "back to [" + head_->player.name + "]";
    return text;
}

std::vector<Player> CircularLinkedList::toVector() const
{
    std::vector<Player> players;
    const PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {
        players.push_back(node->player);
        node = node->next;
    }
    return players;
}

bool CircularLinkedList::setCurrent(int playerId)
{
    PlayerNode* node = searchPlayer(playerId);
    if (node == nullptr) {
        return false;
    }
    current_ = node;
    lastOp_.set("setCurrent", "O(n)", playerId, true);
    return true;
}

PlayerNode* CircularLinkedList::findPredecessor(const PlayerNode* node) const
{
    // Walk around the circle until we reach the node whose next is 'node'.
    PlayerNode* walker = head_;
    for (int i = 0; i < size_; i++) {
        if (walker->next == node) {
            return walker;
        }
        walker = walker->next;
    }
    return nullptr;
}

PlayerNode* CircularLinkedList::stepOnce(PlayerNode* from) const
{
    return clockwise_ ? from->next : findPredecessor(from);
}

PlayerNode* CircularLinkedList::nextActiveFrom(PlayerNode* from) const
{
    // Try at most size_ steps so a table full of disconnected players
    // can never cause an infinite loop.
    PlayerNode* candidate = from;
    for (int i = 0; i < size_; i++) {
        candidate = stepOnce(candidate);
        if (candidate->player.status == PlayerStatus::Active) {
            return candidate;
        }
    }
    return nullptr;
}

PlayerNode* CircularLinkedList::moveToNext()
{
    if (current_ == nullptr) {
        lastOp_.set("moveToNext", "O(1)", -1, false);
        return nullptr;
    }
    PlayerNode* next = nextActiveFrom(current_);
    std::string cost = clockwise_ ? "O(1)" : "O(n)";
    if (next == nullptr) {
        lastOp_.set("moveToNext", cost, -1, false);
        return nullptr;             // nobody is active
    }
    current_ = next;
    lastOp_.set("moveToNext", cost, current_->player.id, true);
    return current_;
}

PlayerNode* CircularLinkedList::skipNext()
{
    if (moveToNext() == nullptr) {  // the skipped player
        return nullptr;
    }
    PlayerNode* result = moveToNext();
    if (result != nullptr) {
        lastOp_.set("skipNext", clockwise_ ? "O(1)" : "O(n)", result->player.id, true);
    }
    return result;
}

PlayerNode* CircularLinkedList::peekNext() const
{
    if (current_ == nullptr) {
        return nullptr;
    }
    return nextActiveFrom(current_);
}

void CircularLinkedList::reverseDirection()
{
    clockwise_ = !clockwise_;
    lastOp_.set("reverseDirection", "O(1)", current_ ? current_->player.id : -1, true);
}

int CircularLinkedList::activeCount() const
{
    int total = 0;
    const PlayerNode* node = head_;
    for (int i = 0; i < size_; i++) {
        if (node->player.status == PlayerStatus::Active) {
            total++;
        }
        node = node->next;
    }
    return total;
}

bool CircularLinkedList::checkIntegrity() const
{
    if (head_ == nullptr) {
        return tail_ == nullptr && current_ == nullptr && size_ == 0;
    }
    if (tail_ == nullptr || tail_->next != head_) {
        return false;
    }
    // After exactly size_ steps we must be back at head, and the node
    // before head must be tail. current_ must be one of the nodes.
    const PlayerNode* node = head_;
    bool currentFound = false;
    for (int i = 0; i < size_; i++) {
        if (node == nullptr) {
            return false;
        }
        if (node == current_) {
            currentFound = true;
        }
        if (i == size_ - 1 && node != tail_) {
            return false;
        }
        node = node->next;
    }
    return node == head_ && currentFound;
}

void CircularLinkedList::clear()
{
    if (head_ != nullptr) {
        tail_->next = nullptr;      // break the circle first
        PlayerNode* node = head_;
        while (node != nullptr) {
            PlayerNode* nextNode = node->next;
            delete node;
            node = nextNode;
        }
    }
    head_ = nullptr;
    tail_ = nullptr;
    current_ = nullptr;
    size_ = 0;
    clockwise_ = true;
    lastOp_.set("clear", "O(n)", -1, true);
}
