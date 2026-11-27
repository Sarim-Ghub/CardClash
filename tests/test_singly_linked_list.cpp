// Tests for SinglyLinkedList (player hand).

#include "TestFramework.h"
#include "../src/datastructures/SinglyLinkedList.h"

static Card red(int id, int n)   { return Card(id, CardColor::Red, CardType::Number, n); }
static Card blue(int id, int n)  { return Card(id, CardColor::Blue, CardType::Number, n); }

int main()
{
    test::section("empty list");
    {
        SinglyLinkedList hand;
        CHECK(hand.isEmpty());
        CHECK(hand.count() == 0);
        CHECK(hand.head() == nullptr && hand.tail() == nullptr);
        CHECK(hand.searchById(1) == nullptr);
        CHECK(!hand.deleteById(1));                 // delete from empty list
        CHECK(!hand.updateCard(1, red(1, 5)));      // update missing record
        CHECK(hand.display() == "(empty hand)");
        Card c;
        CHECK(!hand.cardAt(0, c));
        hand.clear();                               // clear empty list is safe
        CHECK(hand.isEmpty());
    }

    test::section("insert at beginning / end / position");
    {
        SinglyLinkedList hand;
        CHECK(hand.insertAtEnd(red(1, 1)));              // [1]
        CHECK(hand.insertAtBeginning(red(2, 2)));        // [2,1]
        CHECK(hand.insertAtEnd(red(3, 3)));              // [2,1,3]
        CHECK(hand.insertAtPosition(red(4, 4), 1));      // [2,4,1,3]
        CHECK(hand.insertAtPosition(red(5, 5), 0));      // [5,2,4,1,3]
        CHECK(hand.insertAtPosition(red(6, 6), 5));      // [5,2,4,1,3,6]
        CHECK(!hand.insertAtPosition(red(7, 7), 9));     // bad position
        CHECK(!hand.insertAtPosition(red(7, 7), -1));
        CHECK(hand.count() == 6);
        CHECK(hand.countByTraversal() == 6);
        int expected[] = {5, 2, 4, 1, 3, 6};
        for (int i = 0; i < 6; i++) {
            Card c;
            CHECK(hand.cardAt(i, c) && c.id == expected[i]);
        }
        CHECK(hand.head()->card.id == 5);
        CHECK(hand.tail()->card.id == 6);
        CHECK(hand.tail()->next == nullptr);
    }

    test::section("duplicates and invalid cards are rejected");
    {
        SinglyLinkedList hand;
        CHECK(hand.insertAtEnd(red(1, 1)));
        CHECK(!hand.insertAtEnd(blue(1, 9)));            // duplicate id
        CHECK(!hand.insertAtBeginning(red(1, 1)));
        CHECK(!hand.insertAtEnd(Card(2, CardColor::Red, CardType::Number, 12)));  // number > 9
        CHECK(!hand.insertAtEnd(Card(3, CardColor::Wild, CardType::Skip)));       // skip w/o colour
        CHECK(!hand.insertAtEnd(Card(-5, CardColor::Red, CardType::Number, 1)));  // bad id
        CHECK(!hand.lastOperation().success);
        CHECK(hand.count() == 1);
    }

    test::section("delete head / middle / tail / single node");
    {
        SinglyLinkedList hand;
        for (int i = 1; i <= 4; i++) hand.insertAtEnd(red(i, i));   // [1,2,3,4]
        Card removed;
        CHECK(hand.deleteById(1, removed) && removed.id == 1);      // head
        CHECK(hand.head()->card.id == 2);
        CHECK(hand.deleteById(3));                                  // middle
        CHECK(hand.deleteById(4));                                  // tail
        CHECK(hand.tail()->card.id == 2);
        CHECK(hand.tail()->next == nullptr);
        CHECK(!hand.deleteById(99));                                // missing
        CHECK(hand.deleteById(2));                                  // single node
        CHECK(hand.isEmpty() && hand.head() == nullptr && hand.tail() == nullptr);
        CHECK(hand.insertAtEnd(red(10, 0)));                        // works after emptying
        CHECK(hand.head() == hand.tail());
    }

    test::section("search by id / colour / type");
    {
        SinglyLinkedList hand;
        hand.insertAtEnd(red(1, 5));
        hand.insertAtEnd(blue(2, 5));
        hand.insertAtEnd(Card(3, CardColor::Red, CardType::Skip));
        hand.insertAtEnd(Card(4, CardColor::Wild, CardType::Wild));
        CHECK(hand.searchById(3) != nullptr && hand.searchById(3)->type == CardType::Skip);
        CHECK(hand.searchByColor(CardColor::Red).size() == 2);
        CHECK(hand.searchByColor(CardColor::Green).empty());
        CHECK(hand.searchByType(CardType::Number).size() == 2);
        CHECK(hand.searchByType(CardType::Wild).size() == 1);
        CHECK(hand.contains(4) && !hand.contains(40));
    }

    test::section("update");
    {
        SinglyLinkedList hand;
        hand.insertAtEnd(Card(1, CardColor::Wild, CardType::Wild));
        // choose a colour for the wild card
        CHECK(hand.updateCard(1, Card(1, CardColor::Green, CardType::Wild)));
        CHECK(hand.searchById(1)->color == CardColor::Green);
        CHECK(!hand.updateCard(1, Card(2, CardColor::Green, CardType::Wild)));   // id change
        CHECK(!hand.updateCard(1, Card(1, CardColor::Red, CardType::Number, 10))); // invalid
        CHECK(!hand.updateCard(5, Card(5, CardColor::Red, CardType::Number, 1))); // missing
    }

    test::section("display and clear");
    {
        SinglyLinkedList hand;
        hand.insertAtEnd(red(1, 7));
        hand.insertAtEnd(Card(2, CardColor::Blue, CardType::Skip));
        CHECK(hand.display() == "[Red 7] -> [Blue Skip] -> NULL");
        for (int i = 3; i < 200; i++) hand.insertAtEnd(blue(i, i % 10));
        CHECK(hand.count() == 199);
        hand.clear();
        CHECK(hand.isEmpty() && hand.count() == 0 && hand.countByTraversal() == 0);
    }

    return test::finish("SinglyLinkedList");
}
