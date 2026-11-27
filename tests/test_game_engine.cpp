// Tests for DeckManager, RuleValidator, GameEngine and the sample match.

#include "TestFramework.h"
#include "../src/engine/DeckManager.h"
#include "../src/engine/GameEngine.h"
#include "../src/engine/RuleValidator.h"
#include "../src/engine/SampleMatch.h"

// Short helpers to build cards with ids chosen by the test.
static Card R(int id, int n) { return Card(id, CardColor::Red, CardType::Number, n); }
static Card B(int id, int n) { return Card(id, CardColor::Blue, CardType::Number, n); }
static Card G(int id, int n) { return Card(id, CardColor::Green, CardType::Number, n); }
static Card Y(int id, int n) { return Card(id, CardColor::Yellow, CardType::Number, n); }
static Card act(int id, CardColor c, CardType t) { return Card(id, c, t); }
static Card wild(int id) { return Card(id, CardColor::Wild, CardType::Wild); }
static Card wild4(int id) { return Card(id, CardColor::Wild, CardType::WildDrawFour); }

static void addPlayers(GameEngine& e, int count)
{
    const char* names[4] = {"Ali", "Sara", "Hamza", "Zoya"};
    for (int i = 0; i < count; i++) {
        e.addPlayer(i + 1, names[i]);
    }
}

// Count all cards in hands + both piles. Must always be the same.
static int totalCards(const GameEngine& e)
{
    int total = e.drawPile().size() + e.discardPile().size();
    std::vector<Player> players = e.players().toVector();
    for (const Player& p : players) {
        total += e.handCount(p.id);
    }
    return total;
}

int main()
{
    test::section("deck: 108 unique valid cards with correct counts");
    {
        CardStack deck;
        DeckManager::buildDeck(deck);
        CHECK(deck.size() == 108);
        std::vector<Card> cards = deck.toVectorTopFirst();
        bool seen[108] = {false};
        bool allValid = true, unique = true;
        int numbers = 0, skips = 0, reverses = 0, drawTwos = 0, wilds = 0, wild4s = 0, zeros = 0;
        for (const Card& c : cards) {
            allValid = allValid && c.isValid();
            if (c.id < 0 || c.id >= 108 || seen[c.id]) unique = false; else seen[c.id] = true;
            switch (c.type) {
            case CardType::Number: numbers++; if (c.number == 0) zeros++; break;
            case CardType::Skip: skips++; break;
            case CardType::Reverse: reverses++; break;
            case CardType::DrawTwo: drawTwos++; break;
            case CardType::Wild: wilds++; break;
            case CardType::WildDrawFour: wild4s++; break;
            }
        }
        CHECK(allValid && unique);
        CHECK(numbers == 76 && zeros == 4);
        CHECK(skips == 8 && reverses == 8 && drawTwos == 8);
        CHECK(wilds == 4 && wild4s == 4);
    }

    test::section("deck recycling keeps the top discard");
    {
        CardStack draw, discard;
        discard.push(R(1, 1));
        Card w = wild(2); w.color = CardColor::Blue;      // played wild with chosen colour
        discard.push(w);
        discard.push(G(3, 3));                             // current top
        CHECK(DeckManager::recycleDiscardPile(draw, discard, 9) == 2);
        Card top;
        CHECK(discard.size() == 1 && discard.peek(top) && top.id == 3);
        CHECK(draw.size() == 2 && draw.contains(1) && draw.contains(2));
        std::vector<Card> back = draw.toVectorTopFirst();
        bool wildReset = false;
        for (const Card& c : back) if (c.id == 2) wildReset = c.color == CardColor::Wild;
        CHECK(wildReset);
        CardStack emptyDraw, emptyDiscard;
        CHECK(DeckManager::recycleDiscardPile(emptyDraw, emptyDiscard, 1) == 0);
    }

    test::section("rule validator");
    {
        Card top = R(1, 7);
        CHECK(RuleValidator::matches(R(2, 3), top, CardColor::Red));      // colour
        CHECK(RuleValidator::matches(B(3, 7), top, CardColor::Red));      // number
        CHECK(!RuleValidator::matches(B(4, 3), top, CardColor::Red));
        CHECK(RuleValidator::matches(wild(5), top, CardColor::Red));
        Card skip = act(6, CardColor::Red, CardType::Skip);
        CHECK(RuleValidator::matches(act(7, CardColor::Blue, CardType::Skip), skip, CardColor::Red));
        CHECK(!RuleValidator::matches(act(8, CardColor::Blue, CardType::Reverse), skip, CardColor::Red));
        // After a wild chose Green, only Green (or wild) matches.
        Card w = wild(9); w.color = CardColor::Green;
        CHECK(RuleValidator::matches(G(10, 2), w, CardColor::Green));
        CHECK(!RuleValidator::matches(R(11, 2), w, CardColor::Green));

        SinglyLinkedList hand;
        hand.insertAtEnd(wild4(20));
        hand.insertAtEnd(B(21, 7));
        CHECK(RuleValidator::canPlayWildDrawFour(hand, CardColor::Red));    // no red card
        hand.insertAtEnd(R(22, 1));
        CHECK(!RuleValidator::canPlayWildDrawFour(hand, CardColor::Red));   // has red
        CHECK(!RuleValidator::isPlayable(wild4(20), hand, top, CardColor::Red, 0));
    }

    test::section("setup validation");
    {
        GameEngine e;
        CHECK(!e.startMatch(1).ok);                         // no players
        CHECK(e.addPlayer(1, "Ali").ok);
        CHECK(!e.startMatch(1).ok);                         // only one player
        CHECK(!e.addPlayer(1, "Copy").ok);                  // duplicate id
        CHECK(!e.addPlayer(2, "Ali").ok);                   // duplicate name
        CHECK(!e.addPlayer(3, "  ").ok);                    // empty name
        e.addPlayer(2, "Sara"); e.addPlayer(3, "Hamza"); e.addPlayer(4, "Zoya");
        CHECK(!e.addPlayer(5, "Bilal").ok);                 // full
        CHECK(!e.playCard(1, 0).ok);                        // not started
    }

    test::section("start: deal 7 each, first card not wild, cards conserved");
    {
        for (unsigned int seed = 1; seed <= 30; seed++) {
            GameEngine e;
            addPlayers(e, 4);
            CHECK(e.startMatch(seed).ok);
            Card top;
            CHECK(e.topCard(top) && !top.isWild());
            CHECK(totalCards(e) == 108);
            CHECK(e.phase() == GamePhase::Playing);
            CHECK(e.history().isLocked());
            int dealt = 0;
            for (int id = 1; id <= 4; id++) dealt += e.handCount(id);
            CHECK(dealt >= 28 && dealt <= 30);              // 30 if first card was Draw Two
        }
    }

    test::section("normal turns, invalid and out-of-turn moves");
    {
        GameEngine e;
        addPlayers(e, 3);
        CHECK(e.startScenario({{R(1, 5), B(2, 9)}, {R(3, 1), Y(4, 4)}, {G(5, 2), G(6, 6)}},
                              R(100, 7), {Y(50, 0), Y(51, 1)}).ok);
        CHECK(e.currentPlayerId() == 1);
        CHECK(!e.playCard(2, 3).ok);                        // Sara out of turn
        CHECK(!e.playCard(1, 3).ok);                        // card not in Ali's hand
        ActionResult bad = e.playCard(1, 2);                // Blue 9 on Red 7
        CHECK(!bad.ok);
        CHECK(e.handCount(1) == 2);                         // nothing changed
        CHECK(e.playableCardIds(1).size() == 1);
        CHECK(e.playableCardIds(2).empty());                // not Sara's turn
        CHECK(e.playCard(1, 1).ok);                         // Red 5
        CHECK(e.handCount(1) == 1);
        CHECK(e.currentPlayerId() == 2);
        CHECK(!e.playCard(1, 2).ok);                        // duplicate action by Ali
        Card top;
        CHECK(e.topCard(top) && top.id == 1);
        CHECK(e.activeColor() == CardColor::Red);
    }

    test::section("skip card");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{act(1, CardColor::Red, CardType::Skip), R(2, 2)}, {B(3, 1)}, {G(4, 2)}},
                        R(100, 7), {});
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.currentPlayerId() == 3);                    // Sara skipped
        CHECK(e.history().searchByAction("SKIPPED").size() == 1);
    }

    test::section("reverse card (3 players) and two-player reverse");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{act(1, CardColor::Red, CardType::Reverse), R(2, 2)}, {B(3, 1)}, {G(4, 2)}},
                        R(100, 7), {});
        CHECK(e.playCard(1, 1).ok);
        CHECK(!e.isClockwise());
        CHECK(e.currentPlayerId() == 3);                    // Ali -> Hamza (backwards)

        GameEngine two;
        addPlayers(two, 2);
        two.startScenario({{act(1, CardColor::Red, CardType::Reverse), R(2, 2)}, {B(3, 1), B(4, 2)}},
                          R(100, 7), {});
        CHECK(two.playCard(1, 1).ok);
        CHECK(two.currentPlayerId() == 1);                  // acts as skip
    }

    test::section("draw two (stacking off)");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{act(1, CardColor::Red, CardType::DrawTwo), R(2, 2)},
                         {B(3, 1)}, {G(4, 2)}},
                        R(100, 7), {Y(50, 0), Y(51, 1), Y(52, 2)});
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.handCount(2) == 3);                         // Sara drew 2
        CHECK(e.currentPlayerId() == 3);                    // and lost her turn
        CHECK(e.stats().cardsDrawn == 2);
    }

    test::section("wild draw four: colour required, rule enforced, effect");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{wild4(1), B(2, 2), R(9, 9)}, {B(3, 1)}, {G(4, 2)}},
                        R(100, 7), {Y(50, 0), Y(51, 1), Y(52, 2), Y(53, 3), Y(54, 4)});
        CHECK(!e.playCard(1, 1, CardColor::Blue).ok);       // Ali still has a red card
        CHECK(e.playCard(1, 9).ok);                         // play Red 9 instead
        // Sara: Blue 1 -> no match with Red 9; she draws Yellow 4 (no match) -> passes
        CHECK(e.drawCard(2).ok);
        CHECK(e.currentPlayerId() == 3);

        GameEngine f;
        addPlayers(f, 3);
        f.startScenario({{wild4(1), B(2, 2), B(5, 5)}, {B(3, 1)}, {G(4, 2)}},
                        R(100, 7), {Y(50, 0), Y(51, 1), Y(52, 2), Y(53, 3), Y(54, 4)});
        CHECK(!f.playCard(1, 1).ok);                        // no colour chosen
        CHECK(f.playCard(1, 1, CardColor::Green).ok);
        CHECK(f.activeColor() == CardColor::Green);
        CHECK(f.handCount(2) == 5);                         // Sara drew 4
        CHECK(f.currentPlayerId() == 3);                    // and is skipped
        Card top;
        CHECK(f.topCard(top) && top.type == CardType::WildDrawFour && top.color == CardColor::Green);
    }

    test::section("plain wild card");
    {
        GameEngine e;
        addPlayers(e, 2);
        e.startScenario({{wild(1), B(2, 2), B(5, 5)}, {B(3, 1), Y(4, 4)}}, R(100, 7), {});
        CHECK(e.playCard(1, 1, CardColor::Yellow).ok);
        CHECK(e.activeColor() == CardColor::Yellow);
        CHECK(e.playableCardIds(2).size() == 1);            // only Yellow 4
    }

    test::section("draw, play drawn card, pass rules");
    {
        GameEngine e;
        addPlayers(e, 2);
        // Draw pile top is Red 3 (playable on Red 7).
        e.startScenario({{B(1, 1), B(2, 2)}, {G(3, 3), G(4, 4)}}, R(100, 7), {Y(50, 0), R(51, 3)});
        CHECK(!e.passTurn(1).ok);                           // must draw first
        CHECK(e.drawCard(1).ok);
        CHECK(e.drawnCardId() == 51);
        CHECK(!e.drawCard(1).ok);                           // cannot draw twice
        CHECK(!e.playCard(1, 1).ok);                        // only the drawn card
        CHECK(e.canPass(1) && !e.canDraw(1));
        CHECK(e.passTurn(1).ok);
        CHECK(e.currentPlayerId() == 2);
        // Sara draws Yellow 0, not playable -> turn passes automatically
        CHECK(e.drawCard(2).ok);
        CHECK(e.currentPlayerId() == 1);
        CHECK(e.playCard(1, 51).ok);                        // Red 3 still playable later
    }

    test::section("empty draw pile is recycled from discard pile");
    {
        GameEngine e;
        addPlayers(e, 2);
        e.startScenario({{R(1, 1), R(2, 2), B(9, 9)}, {R(3, 3), G(4, 4), G(8, 8)}}, R(100, 7), {});
        CHECK(e.drawPile().isEmpty());
        e.playCard(1, 1);                                   // discard: 100, 1
        e.playCard(2, 3);                                   // discard: 100, 1, 3
        CHECK(e.drawCard(1).ok);                            // forces recycle
        CHECK(e.history().searchByAction("RECYCLE").size() == 1);
        Card top;
        CHECK(e.topCard(top) && top.id == 3);               // top discard kept
        CHECK(totalCards(e) == 7);
        CHECK(e.discardPile().size() == 1);
    }

    test::section("nothing to draw at all: turn passes");
    {
        GameEngine e;
        addPlayers(e, 2);
        e.startScenario({{B(1, 1), B(2, 2)}, {G(3, 3), G(4, 4)}}, R(100, 7), {});
        CHECK(e.drawCard(1).ok);
        CHECK(e.currentPlayerId() == 2);
    }

    test::section("CLASH called correctly, and penalty when forgotten");
    {
        GameEngine e;
        addPlayers(e, 2);
        e.startScenario({{R(1, 1), R(2, 2)}, {R(3, 3), R(4, 4), G(5, 5)}}, R(100, 7),
                        {Y(50, 0), Y(51, 1), Y(52, 2), Y(53, 3)});
        CHECK(!e.callClash(2).ok);                          // not Sara's situation
        CHECK(e.callClash(1).ok);                           // Ali: 2 cards, his turn
        CHECK(!e.callClash(1).ok);                          // duplicate call
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.clashPendingPlayerId() == -1);              // safe
        CHECK(e.playCard(2, 3).ok);
        CHECK(e.handCount(1) == 1);                         // no penalty

        GameEngine f;
        addPlayers(f, 2);
        f.startScenario({{R(1, 1), R(2, 2)}, {R(3, 3), R(4, 4), G(5, 5)}}, R(100, 7),
                        {Y(50, 0), Y(51, 1), Y(52, 2), Y(53, 3)});
        CHECK(f.playCard(1, 1).ok);                         // forgot CLASH
        CHECK(f.clashPendingPlayerId() == 1);
        CHECK(f.playCard(2, 3).ok);                         // Sara acts -> penalty
        CHECK(f.handCount(1) == 3);                         // 1 + 2 penalty cards
        CHECK(f.history().searchByAction("PENALTY").size() == 1);

        GameEngine g;
        addPlayers(g, 2);
        g.startScenario({{R(1, 1), R(2, 2)}, {R(3, 3), R(4, 4), G(5, 5)}}, R(100, 7),
                        {Y(50, 0), Y(51, 1)});
        CHECK(g.playCard(1, 1).ok);
        CHECK(g.callClash(1).ok);                           // late, but before Sara acts
        CHECK(g.playCard(2, 3).ok);
        CHECK(g.handCount(1) == 1);                         // no penalty
    }

    test::section("winner detection, scoring, rematch");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{R(1, 1)}, {B(2, 5), act(3, CardColor::Blue, CardType::Skip)},
                         {wild(4), G(5, 9)}}, R(100, 7), {});
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.phase() == GamePhase::Finished);
        CHECK(e.winnerId() == 1);
        // 5 + 20 + 50 + 9 = 84 points
        CHECK(e.players().searchPlayer(1)->player.score == 84);
        CHECK(!e.history().isLocked());
        CHECK(e.history().searchByAction("WIN").size() == 1);
        CHECK(!e.playCard(2, 2).ok);                        // match over
        CHECK(e.rematch(77).ok);
        CHECK(e.phase() == GamePhase::Playing);
        CHECK(e.players().searchPlayer(1)->player.score == 84);   // score kept
        CHECK(totalCards(e) == 108);
    }

    test::section("stacking (optional rule, off by default)");
    {
        GameEngine e;
        addPlayers(e, 3);
        CHECK(!e.stackingEnabled());
        e.setStackingEnabled(true);
        e.startScenario({{act(1, CardColor::Red, CardType::DrawTwo), R(2, 2), R(7, 7)},
                         {act(3, CardColor::Blue, CardType::DrawTwo), B(4, 4), B(8, 8)},
                         {G(5, 5), G(6, 6)}},
                        R(100, 7), {Y(50, 0), Y(51, 1), Y(52, 2), Y(53, 3), Y(54, 4)});
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.pendingDraw() == 2 && e.currentPlayerId() == 2);
        CHECK(!e.playCard(2, 4).ok);                        // must stack or draw
        CHECK(e.playCard(2, 3).ok);                         // stacks
        CHECK(e.pendingDraw() == 4 && e.currentPlayerId() == 3);
        CHECK(e.drawCard(3).ok);
        CHECK(e.handCount(3) == 6 && e.pendingDraw() == 0);
        CHECK(e.currentPlayerId() == 1);
    }

    test::section("disconnect, reconnect, removal during a match");
    {
        GameEngine e;
        addPlayers(e, 3);
        e.startScenario({{R(1, 1), R(2, 2)}, {R(3, 3), R(4, 4)}, {R(5, 5), R(6, 6)}},
                        R(100, 7), {Y(50, 0)});
        CHECK(e.disconnectPlayer(2).ok);
        CHECK(!e.disconnectPlayer(2).ok);
        CHECK(e.playCard(1, 1).ok);
        CHECK(e.currentPlayerId() == 3);                    // Sara skipped while offline
        CHECK(!e.playCard(2, 3).ok);
        CHECK(e.reconnectPlayer(2).ok);
        CHECK(e.playCard(3, 5).ok);
        CHECK(e.currentPlayerId() == 1);
        CHECK(e.disconnectPlayer(1).ok);                    // current player drops
        CHECK(e.currentPlayerId() == 2);
        CHECK(e.removePlayer(3).ok);                        // Hamza leaves
        CHECK(e.phase() == GamePhase::Finished);            // only Sara connected
        CHECK(e.winnerId() == 2);
        CHECK(e.players().checkIntegrity());
    }

    test::section("history replay goes back and forward");
    {
        GameEngine e;
        addPlayers(e, 2);
        e.startScenario({{R(1, 1), R(2, 2), B(9, 9)}, {R(3, 3), G(4, 4)}}, R(100, 7), {});
        e.playCard(1, 1);
        e.playCard(2, 3);
        CHECK(e.history().size() == 3);                     // START, PLAY, PLAY
        CHECK(e.replayFirst() && e.replayCurrent()->action == "START");
        CHECK(e.replayNext() && e.replayCurrent()->cardInfo == "Red 1");
        CHECK(e.replayCurrent()->stateSnapshot.find("top=Red 1") != std::string::npos);
        CHECK(e.replayLast() && e.replayCurrent()->cardInfo == "Red 3");
        CHECK(e.replayPrevious() && e.replayCurrent()->playerName == "Ali");
        CHECK(e.history().size() == 3);                     // replay changed nothing
    }

    test::section("deterministic sample match plays to the end");
    {
        GameEngine a, b;
        CHECK(SampleMatch::addSamplePlayers(a));
        CHECK(SampleMatch::addSamplePlayers(b));
        a.startMatch(SampleMatch::DEFAULT_SEED);
        b.startMatch(SampleMatch::DEFAULT_SEED);
        int actionsA = SampleMatch::playToEnd(a);
        int actionsB = SampleMatch::playToEnd(b);
        CHECK(a.phase() == GamePhase::Finished);
        CHECK(a.winnerId() != -1);
        CHECK(actionsA == actionsB && a.winnerId() == b.winnerId());   // same every run
        CHECK(a.history().size() == b.history().size());
        CHECK(totalCards(a) == 108);
        std::cout << "  sample match: winner id " << a.winnerId() << ", "
                  << a.stats().totalTurns << " turns, " << a.history().size() << " moves\n";
    }

    test::section("many random matches finish and conserve cards");
    {
        bool allFinished = true, conserved = true, integrity = true;
        for (unsigned int seed = 1; seed <= 200; seed++) {
            GameEngine e;
            SampleMatch::addSamplePlayers(e);
            if (seed % 3 == 0) e.setStackingEnabled(true);
            e.startMatch(seed);
            SampleMatch::playToEnd(e, 5000);
            allFinished = allFinished && e.phase() == GamePhase::Finished;
            conserved = conserved && totalCards(e) == 108;
            integrity = integrity && e.players().checkIntegrity();
        }
        CHECK(allFinished);
        CHECK(conserved);
        CHECK(integrity);
    }

    return test::finish("GameEngine");
}
