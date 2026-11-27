// Tests for CircularLinkedList (player turn rotation).

#include "TestFramework.h"
#include "../src/datastructures/CircularLinkedList.h"

static int currentId(const CircularLinkedList& list)
{
    return list.getCurrent() ? list.getCurrent()->player.id : -1;
}

static void addFour(CircularLinkedList& t)
{
    t.addPlayer(Player(1, "Ali"));
    t.addPlayer(Player(2, "Sara"));
    t.addPlayer(Player(3, "Hamza"));
    t.addPlayer(Player(4, "Zoya"));
}

int main()
{
    test::section("empty list");
    {
        CircularLinkedList t;
        CHECK(t.isEmpty() && t.size() == 0);
        CHECK(t.getCurrent() == nullptr);
        CHECK(t.moveToNext() == nullptr);
        CHECK(t.peekNext() == nullptr);
        CHECK(!t.removePlayer(1));
        CHECK(t.searchPlayer(1) == nullptr);
        CHECK(t.checkIntegrity());
        CHECK(t.display() == "(no players)");
    }

    test::section("single player points to itself");
    {
        CircularLinkedList t;
        CHECK(t.addPlayer(Player(1, "Ali")));
        CHECK(t.head() == t.tail() && t.head()->next == t.head());
        CHECK(t.moveToNext()->player.id == 1);
        CHECK(t.checkIntegrity());
    }

    test::section("add players and validation");
    {
        CircularLinkedList t(4);
        addFour(t);
        CHECK(t.size() == 4 && t.isFull());
        CHECK(t.tail()->next == t.head());                 // last -> first
        CHECK(!t.addPlayer(Player(5, "Extra")));            // full room
        CircularLinkedList u(4);
        CHECK(u.addPlayer(Player(1, "Ali")));
        CHECK(!u.addPlayer(Player(1, "Other")));            // duplicate id
        CHECK(!u.addPlayer(Player(2, "Ali")));              // duplicate name
        CHECK(!u.addPlayer(Player(3, "")));                 // empty name
        CHECK(!u.addPlayer(Player(4, "   ")));              // blank name
        CHECK(!u.addPlayer(Player(-1, "Neg")));             // invalid id
        CHECK(u.size() == 1);
        CHECK(t.checkIntegrity());
    }

    test::section("normal clockwise turns wrap around");
    {
        CircularLinkedList t;
        addFour(t);
        CHECK(currentId(t) == 1);
        int expected[] = {2, 3, 4, 1, 2};
        for (int id : expected) {
            CHECK(t.moveToNext()->player.id == id);
        }
        CHECK(t.peekNext()->player.id == 3);
        CHECK(currentId(t) == 2);                           // peek does not move
    }

    test::section("reverse direction uses predecessor");
    {
        CircularLinkedList t;
        addFour(t);                                         // current = Ali(1)
        t.reverseDirection();
        CHECK(!t.isClockwise());
        CHECK(t.moveToNext()->player.id == 4);              // Ali -> Zoya
        CHECK(t.moveToNext()->player.id == 3);
        t.reverseDirection();
        CHECK(t.moveToNext()->player.id == 4);
    }

    test::section("skip next player");
    {
        CircularLinkedList t;
        addFour(t);
        CHECK(t.skipNext()->player.id == 3);                // 1 skips 2
        t.reverseDirection();
        CHECK(t.skipNext()->player.id == 1);                // 3 skips 2 backwards
    }

    test::section("two-player reverse acts like skip");
    {
        CircularLinkedList t;
        t.addPlayer(Player(1, "Ali"));
        t.addPlayer(Player(2, "Sara"));
        // In 2 players, after reverse the same player plays again:
        // reverse + skipNext lands back on the current player.
        t.reverseDirection();
        CHECK(t.skipNext()->player.id == 1);
    }

    test::section("remove players during rotation");
    {
        CircularLinkedList t;
        addFour(t);
        t.moveToNext();                                     // current = Sara(2)
        CHECK(t.removePlayer(2));                           // remove current
        CHECK(currentId(t) == 3);                           // turn passes on
        CHECK(t.checkIntegrity());
        CHECK(t.removePlayer(1));                           // remove head
        CHECK(t.head()->player.id == 3 && t.tail()->next == t.head());
        CHECK(t.removePlayer(4));                           // remove tail
        CHECK(t.tail()->player.id == 3 && t.head() == t.tail());
        CHECK(t.head()->next == t.head());
        CHECK(!t.removePlayer(99));                         // missing
        CHECK(t.removePlayer(3));                           // last one
        CHECK(t.isEmpty() && t.checkIntegrity());
    }

    test::section("remove current while counter-clockwise");
    {
        CircularLinkedList t;
        addFour(t);
        t.reverseDirection();                               // current = Ali(1)
        CHECK(t.removePlayer(1));
        CHECK(currentId(t) == 4);                           // previous in reverse order
        CHECK(t.checkIntegrity());
    }

    test::section("disconnected players are skipped");
    {
        CircularLinkedList t;
        addFour(t);
        CHECK(t.setStatus(2, PlayerStatus::Disconnected));
        CHECK(t.activeCount() == 3);
        CHECK(t.moveToNext()->player.id == 3);              // Sara skipped
        CHECK(t.setStatus(3, PlayerStatus::Disconnected));
        CHECK(t.setStatus(4, PlayerStatus::Disconnected));
        CHECK(t.setStatus(1, PlayerStatus::Disconnected));
        CHECK(t.moveToNext() == nullptr);                   // nobody active, no infinite loop
        CHECK(t.setStatus(2, PlayerStatus::Active));        // reconnect
        CHECK(t.moveToNext()->player.id == 2);
        CHECK(!t.setStatus(77, PlayerStatus::Active));
    }

    test::section("search, update, display");
    {
        CircularLinkedList t;
        addFour(t);
        CHECK(t.searchPlayer(3)->player.name == "Hamza");
        CHECK(t.updatePlayer(3, "Hamza K", 120));
        CHECK(t.searchPlayer(3)->player.score == 120);
        CHECK(!t.updatePlayer(3, "", 10));                  // empty name
        CHECK(!t.updatePlayer(3, "Ali", 10));               // name taken
        CHECK(!t.updatePlayer(3, "X", -5));                 // negative score
        CHECK(!t.updatePlayer(9, "X", 1));                  // missing
        CHECK(t.display() == "[Ali *] -> [Sara] -> [Hamza K] -> [Zoya] -> back to [Ali]");
        CHECK(t.toVector().size() == 4);
    }

    test::section("each node owns a hand (singly linked list)");
    {
        CircularLinkedList t;
        addFour(t);
        PlayerNode* ali = t.searchPlayer(1);
        CHECK(ali->hand != nullptr && ali->hand->isEmpty());
        ali->hand->insertAtEnd(Card(1, CardColor::Red, CardType::Number, 3));
        CHECK(t.searchPlayer(1)->hand->count() == 1);
        CHECK(t.removePlayer(1));                           // hand freed with node
        t.clear();
        CHECK(t.isEmpty() && t.checkIntegrity());
    }

    return test::finish("CircularLinkedList");
}
