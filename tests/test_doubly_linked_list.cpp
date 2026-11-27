// Tests for DoublyLinkedList (game history and replay).

#include "TestFramework.h"
#include "../src/datastructures/DoublyLinkedList.h"

static MoveRecord move(int id, int player, const std::string& action, const std::string& card = "")
{
    MoveRecord r;
    r.moveId = id;
    r.playerId = player;
    r.playerName = "P" + std::to_string(player);
    r.action = action;
    r.cardInfo = card;
    r.timestamp = 1000 + id;
    r.stateSnapshot = "top=" + card;
    return r;
}

int main()
{
    test::section("empty history");
    {
        DoublyLinkedList h;
        CHECK(h.isEmpty() && h.size() == 0);
        CHECK(h.searchById(1) == nullptr);
        CHECK(!h.deleteById(1));
        CHECK(!h.updateNote(1, "x"));
        CHECK(!h.replayFirst() && !h.replayNext() && !h.replayPrevious());
        CHECK(h.replayCurrent() == nullptr);
        CHECK(h.displayForward() == "(no moves)");
        CHECK(h.nextMoveId() == 1);
    }

    test::section("append and both traversals");
    {
        DoublyLinkedList h;
        CHECK(h.append(move(1, 1, "PLAY", "Red 5")));
        CHECK(h.append(move(2, 2, "DRAW")));
        CHECK(h.append(move(3, 1, "PLAY", "Red Skip")));
        CHECK(h.size() == 3 && h.nextMoveId() == 4);
        CHECK(h.head()->prev == nullptr && h.tail()->next == nullptr);
        CHECK(h.head()->next->prev == h.head());
        CHECK(h.tail()->prev->next == h.tail());
        auto fwd = h.toVectorForward();
        auto bwd = h.toVectorBackward();
        CHECK(fwd.size() == 3 && bwd.size() == 3);
        CHECK(fwd[0].moveId == 1 && fwd[2].moveId == 3);
        CHECK(bwd[0].moveId == 3 && bwd[2].moveId == 1);
        CHECK(h.displayForward().find("#1 P1 PLAY Red 5") != std::string::npos);
    }

    test::section("duplicate / out-of-order / invalid move ids rejected");
    {
        DoublyLinkedList h;
        CHECK(h.append(move(1, 1, "PLAY")));
        CHECK(!h.append(move(1, 1, "PLAY")));     // duplicate
        CHECK(!h.append(move(0, 1, "PLAY")));     // older
        CHECK(!h.append(move(5, 1, "")));         // empty action
        CHECK(h.size() == 1);
    }

    test::section("locked history (active match) cannot be edited destructively");
    {
        DoublyLinkedList h;
        h.append(move(1, 1, "PLAY"));
        h.append(move(2, 2, "PLAY"));
        h.setLocked(true);
        CHECK(!h.deleteById(1));
        CHECK(!h.insertAtBeginning(move(9, 1, "PLAY")));
        CHECK(!h.clear());
        CHECK(h.size() == 2);
        CHECK(h.append(move(3, 1, "DRAW")));       // appending is still allowed
        CHECK(h.updateNote(2, "good move"));       // note is the eligible field
        CHECK(h.searchById(2)->note == "good move");
        h.setLocked(false);
        CHECK(h.clear() && h.isEmpty());
    }

    test::section("delete head / middle / tail / single (unlocked sandbox)");
    {
        DoublyLinkedList h;
        for (int i = 1; i <= 4; i++) h.append(move(i, i, "PLAY"));
        CHECK(h.deleteById(1));
        CHECK(h.head()->record.moveId == 2 && h.head()->prev == nullptr);
        CHECK(h.deleteById(3));
        CHECK(h.head()->next->record.moveId == 4 && h.tail()->prev == h.head());
        CHECK(h.deleteById(4));
        CHECK(h.tail() == h.head() && h.tail()->next == nullptr);
        CHECK(!h.deleteById(42));
        CHECK(h.deleteById(2));
        CHECK(h.isEmpty() && h.head() == nullptr && h.tail() == nullptr);
    }

    test::section("insert at beginning (sandbox)");
    {
        DoublyLinkedList h;
        CHECK(h.insertAtBeginning(move(5, 1, "PLAY")));
        CHECK(h.insertAtBeginning(move(4, 1, "DRAW")));
        CHECK(!h.insertAtBeginning(move(5, 1, "DRAW")));   // duplicate id
        CHECK(h.head()->record.moveId == 4 && h.tail()->record.moveId == 5);
        CHECK(h.tail()->prev == h.head());
    }

    test::section("search");
    {
        DoublyLinkedList h;
        h.append(move(1, 1, "PLAY"));
        h.append(move(2, 2, "DRAW"));
        h.append(move(3, 1, "DRAW"));
        CHECK(h.searchById(2) != nullptr && h.searchById(2)->playerId == 2);
        CHECK(h.searchByPlayer(1).size() == 2);
        CHECK(h.searchByPlayer(7).empty());
        CHECK(h.searchByAction("DRAW").size() == 2);
    }

    test::section("replay navigation with prev/next pointers");
    {
        DoublyLinkedList h;
        for (int i = 1; i <= 3; i++) h.append(move(i, 1, "PLAY", "card" + std::to_string(i)));
        CHECK(h.replayFirst() && h.replayCurrent()->moveId == 1);
        CHECK(!h.replayPrevious() && h.replayCurrent()->moveId == 1);   // stays at start
        CHECK(h.replayNext() && h.replayCurrent()->moveId == 2);
        CHECK(h.replayNext() && h.replayCurrent()->moveId == 3);
        CHECK(!h.replayNext() && h.replayCurrent()->moveId == 3);       // stays at end
        CHECK(h.replayPrevious() && h.replayCurrent()->moveId == 2);
        CHECK(h.replayCurrent()->stateSnapshot == "top=card2");
        CHECK(h.replayLast() && h.replayCurrent()->moveId == 3);
        // deleting the node under the cursor moves the cursor safely
        h.replayFirst();
        h.replayNext();
        CHECK(h.deleteById(2));
        CHECK(h.replayCurrent() != nullptr && h.replayCurrent()->moveId == 3);
    }

    return test::finish("DoublyLinkedList");
}
