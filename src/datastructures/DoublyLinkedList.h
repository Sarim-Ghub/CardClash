// DoublyLinkedList.h
// Doubly linked list used for the GAME HISTORY (every move of a match).
//
//   nullptr <- [Move 1] <-> [Move 2] <-> [Move 3] -> nullptr
//               ^ head                    ^ tail
//
// The 'prev' and 'next' pointers let the replay viewer step backward
// and forward through the match.
//
// History of an ACTIVE match is locked: moves can only be appended and
// annotated (note field). Deleting or inserting in the middle is allowed
// only when the list is unlocked (finished match or academic sandbox),
// so gameplay records can never be invalidated during play.

#ifndef CARDCLASH_DOUBLYLINKEDLIST_H
#define CARDCLASH_DOUBLYLINKEDLIST_H

#include <string>
#include <vector>

#include "OperationInfo.h"

struct MoveRecord {
    int moveId = 0;               // unique, increasing
    int playerId = -1;
    std::string playerName;
    std::string action;           // "PLAY", "DRAW", "PASS", "CLASH", "PENALTY", ...
    std::string cardInfo;         // e.g. "Red 7", empty if no card involved
    long long timestamp = 0;      // milliseconds since epoch
    std::string stateSnapshot;    // game state after this move (used by replay)
    std::string note;             // the only field that may be edited later
};

struct HistoryNode {
    MoveRecord record;
    HistoryNode* prev;
    HistoryNode* next;

    explicit HistoryNode(const MoveRecord& r) : record(r), prev(nullptr), next(nullptr) {}
};

class DoublyLinkedList {
public:
    DoublyLinkedList();
    ~DoublyLinkedList();

    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    // ---- Lock (active match protection) ----
    void setLocked(bool locked) { locked_ = locked; }
    bool isLocked() const { return locked_; }

    // ---- Insertion ----
    bool append(const MoveRecord& record);             // O(1), always allowed
    bool insertAtBeginning(const MoveRecord& record);  // O(1), only when unlocked

    // ---- Deletion (only when unlocked) ----
    bool deleteById(int moveId);                       // O(n)

    // ---- Searching ----
    const MoveRecord* searchById(int moveId) const;            // O(n)
    std::vector<MoveRecord> searchByPlayer(int playerId) const;// O(n)
    std::vector<MoveRecord> searchByAction(const std::string& action) const; // O(n)

    // ---- Update (eligible field only: note) ----
    bool updateNote(int moveId, const std::string& note);      // O(n)

    // ---- Traversal ----
    std::string displayForward() const;    // head -> tail using next
    std::string displayBackward() const;   // tail -> head using prev
    std::vector<MoveRecord> toVectorForward() const;
    std::vector<MoveRecord> toVectorBackward() const;

    // ---- Read-only replay cursor ----
    bool replayFirst();                    // cursor = head
    bool replayLast();                     // cursor = tail
    bool replayNext();                     // cursor = cursor->next
    bool replayPrevious();                 // cursor = cursor->prev
    const MoveRecord* replayCurrent() const;

    // ---- Information / cleanup ----
    int size() const { return size_; }
    bool isEmpty() const { return head_ == nullptr; }
    int nextMoveId() const { return lastMoveId_ + 1; }
    bool clear();                          // only when unlocked

    const HistoryNode* head() const { return head_; }
    const HistoryNode* tail() const { return tail_; }
    const HistoryNode* replayCursor() const { return cursor_; }
    const OperationInfo& lastOperation() const { return lastOp_; }

private:
    HistoryNode* head_;
    HistoryNode* tail_;
    HistoryNode* cursor_;   // used only by the replay viewer
    int size_;
    int lastMoveId_;
    bool locked_;
    OperationInfo lastOp_;

    void deleteAllNodes();
    static std::string recordToString(const MoveRecord& r);
};

#endif
