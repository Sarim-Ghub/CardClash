// Tests for CardStack (draw/discard piles) and PlayerQueue (waiting players).

#include "TestFramework.h"
#include "../src/datastructures/CardStack.h"
#include "../src/datastructures/PlayerQueue.h"

static Card num(int id, int n) { return Card(id, CardColor::Green, CardType::Number, n); }

static WaitingPlayer waiting(int id, const std::string& name)
{
    WaitingPlayer w;
    w.playerId = id;
    w.name = name;
    w.roomCode = "ROOM42";
    return w;
}

int main()
{
    test::section("stack: empty / underflow");
    {
        CardStack s("draw pile");
        Card c;
        CHECK(s.isEmpty() && s.size() == 0);
        CHECK(!s.pop(c));                    // underflow
        CHECK(!s.peek(c));
        CHECK(!s.lastOperation().success);
        s.clear();
        s.shuffle(1);                        // safe on empty
        CHECK(s.display() == "(empty draw pile)");
    }

    test::section("stack: LIFO push / pop / peek");
    {
        CardStack s;
        for (int i = 1; i <= 3; i++) CHECK(s.push(num(i, i)));
        Card c;
        CHECK(s.size() == 3);
        CHECK(s.peek(c) && c.id == 3);
        CHECK(s.size() == 3);                // peek does not remove
        CHECK(s.pop(c) && c.id == 3);
        CHECK(s.pop(c) && c.id == 2);
        CHECK(s.pop(c) && c.id == 1);
        CHECK(s.isEmpty() && s.top() == nullptr);
        CHECK(!s.push(Card(9, CardColor::Red, CardType::Number, 11)));  // invalid card
    }

    test::section("stack: shuffle keeps every card and is deterministic");
    {
        CardStack a, b;
        for (int i = 0; i < 50; i++) { a.push(num(i, i % 10)); b.push(num(i, i % 10)); }
        a.shuffle(2026);
        b.shuffle(2026);
        CHECK(a.size() == 50);
        bool allPresent = true;
        for (int i = 0; i < 50; i++) allPresent = allPresent && a.contains(i);
        CHECK(allPresent);
        auto va = a.toVectorTopFirst();
        auto vb = b.toVectorTopFirst();
        bool same = true;
        for (int i = 0; i < 50; i++) same = same && va[i].id == vb[i].id;
        CHECK(same);                         // same seed -> same order
        bool moved = false;
        for (int i = 0; i < 50; i++) moved = moved || va[i].id != 49 - i;
        CHECK(moved);                        // order actually changed
    }

    test::section("stack: recycle discard pile into draw pile, keep top discard");
    {
        CardStack draw("draw"), discard("discard");
        for (int i = 1; i <= 5; i++) discard.push(num(i, i));     // top = 5
        Card top;
        discard.pop(top);                    // keep the current top aside
        Card c;
        while (discard.pop(c)) draw.push(c); // move the rest
        discard.push(top);                   // put top discard back
        draw.shuffle(7);
        CHECK(draw.size() == 4 && discard.size() == 1);
        CHECK(discard.peek(c) && c.id == 5);
        CHECK(!draw.contains(5));
    }

    test::section("queue: empty / underflow");
    {
        PlayerQueue q;
        WaitingPlayer w;
        CHECK(q.isEmpty() && q.size() == 0);
        CHECK(!q.dequeue(w));
        CHECK(!q.front(w) && !q.rear(w));
        CHECK(!q.removeById(1));
        CHECK(q.display() == "(queue empty)");
    }

    test::section("queue: FIFO order, front and rear");
    {
        PlayerQueue q;
        CHECK(q.enqueue(waiting(1, "Ali")));
        CHECK(q.enqueue(waiting(2, "Sara")));
        CHECK(q.enqueue(waiting(3, "Hamza")));
        WaitingPlayer w;
        CHECK(q.front(w) && w.playerId == 1);
        CHECK(q.rear(w) && w.playerId == 3);
        CHECK(q.dequeue(w) && w.playerId == 1);
        CHECK(q.dequeue(w) && w.playerId == 2);
        CHECK(q.front(w) && q.rear(w) && w.playerId == 3);   // single node
        CHECK(q.dequeue(w) && w.playerId == 3);
        CHECK(q.isEmpty() && q.rearNode() == nullptr);
        CHECK(q.enqueue(waiting(4, "Zoya")));                // works after emptying
        CHECK(q.frontNode() == q.rearNode());
    }

    test::section("queue: duplicates, invalid input, removal");
    {
        PlayerQueue q;
        CHECK(q.enqueue(waiting(1, "Ali")));
        CHECK(!q.enqueue(waiting(1, "Ali again")));    // duplicate membership
        CHECK(!q.enqueue(waiting(2, "")));             // empty name
        CHECK(!q.enqueue(waiting(-3, "Neg")));
        q.enqueue(waiting(2, "Sara"));
        q.enqueue(waiting(3, "Hamza"));
        CHECK(q.removeById(3));                        // remove rear
        WaitingPlayer w;
        CHECK(q.rear(w) && w.playerId == 2);
        CHECK(q.removeById(1));                        // remove front
        CHECK(q.front(w) && w.playerId == 2);
        CHECK(q.display() == "FRONT [Sara] REAR");
        q.clear();
        CHECK(q.isEmpty() && q.size() == 0);
    }

    return test::finish("CardStack + PlayerQueue");
}
