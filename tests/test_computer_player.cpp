// Tests for the rule-based computer players (Phase 6). Plain C++, no Qt.

#include "TestFramework.h"
#include "../src/engine/ComputerPlayer.h"

static Card N(int id, CardColor c, int n) { return Card(id, c, CardType::Number, n); }
static Card A(int id, CardColor c, CardType t) { return Card(id, c, t); }
static Card W(int id, CardType t) { return Card(id, CardColor::Wild, t); }

static void threePlayers(GameEngine& e)
{
    e.addPlayer(1, "Bot");
    e.addPlayer(2, "Ali");
    e.addPlayer(3, "Sara");
}

int main()
{
    const std::vector<Card> pile = {N(90, CardColor::Green, 1), N(91, CardColor::Green, 2),
                                    N(92, CardColor::Green, 3), N(93, CardColor::Green, 4)};

    test::section("Easy plays the first valid card (head of the hand)");
    {
        GameEngine e;
        threePlayers(e);
        e.startScenario({{N(1, CardColor::Blue, 2), W(2, CardType::Wild), N(3, CardColor::Red, 9)},
                         {N(4, CardColor::Blue, 1), N(5, CardColor::Blue, 5)},
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7)}},
                        N(100, CardColor::Red, 4), pile);
        CardColor color;
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Easy, color) == 2);   // Wild is the first that fits
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Normal, color) == 3); // Normal keeps the Wild
    }

    test::section("Normal attacks the leader with an action card");
    {
        GameEngine e;
        threePlayers(e);
        e.startScenario({{N(1, CardColor::Red, 5), A(2, CardColor::Red, CardType::Skip), N(3, CardColor::Blue, 1)},
                         {N(4, CardColor::Blue, 1)},                                   // Ali: 1 card left
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7), N(8, CardColor::Blue, 8)}},
                        N(100, CardColor::Red, 3), pile);
        CardColor color;
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Normal, color) == 2);  // Skip Ali
        CHECK(ComputerPlayer::playTurn(e, BotLevel::Normal).ok);
        CHECK(e.currentPlayerId() == 3);                                        // Ali was skipped
    }

    test::section("Normal saves action cards when nobody is close to winning");
    {
        GameEngine e;
        threePlayers(e);
        std::vector<Card> many = {N(10, CardColor::Blue, 1), N(11, CardColor::Blue, 2), N(12, CardColor::Blue, 3),
                                  N(13, CardColor::Blue, 4), N(14, CardColor::Blue, 5)};
        std::vector<Card> many2 = {N(20, CardColor::Yellow, 1), N(21, CardColor::Yellow, 2), N(22, CardColor::Yellow, 3),
                                   N(23, CardColor::Yellow, 4), N(24, CardColor::Yellow, 5)};
        e.startScenario({{A(1, CardColor::Red, CardType::Skip), N(2, CardColor::Red, 8), N(3, CardColor::Green, 1)},
                         many, many2},
                        N(100, CardColor::Red, 3), pile);
        CardColor color;
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Normal, color) == 2);  // Red 8, keeps the Skip
    }

    test::section("Normal uses a Wild when nothing else fits, and picks its best colour");
    {
        GameEngine e;
        threePlayers(e);
        e.startScenario({{W(1, CardType::Wild), N(2, CardColor::Blue, 8), N(3, CardColor::Blue, 1)},
                         {N(4, CardColor::Blue, 1), N(5, CardColor::Blue, 5)},
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7)}},
                        N(100, CardColor::Red, 3), pile);
        CardColor color = CardColor::Wild;
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Normal, color) == 1);
        CHECK(color == CardColor::Blue);
        CHECK(ComputerPlayer::playTurn(e, BotLevel::Normal).ok);
        CHECK(e.activeColor() == CardColor::Blue);
    }

    test::section("Normal plays Wild Draw Four on a player about to win");
    {
        GameEngine e;
        threePlayers(e);
        e.startScenario({{W(1, CardType::WildDrawFour), N(2, CardColor::Blue, 3), N(3, CardColor::Green, 7)},
                         {N(4, CardColor::Yellow, 1)},
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7), N(8, CardColor::Blue, 8)}},
                        N(100, CardColor::Red, 3), pile);
        CardColor color;
        CHECK(ComputerPlayer::chooseCard(e, 1, BotLevel::Normal, color) == 1);
        CHECK(ComputerPlayer::playTurn(e, BotLevel::Normal).ok);
        CHECK(e.handCount(2) == 5);                                              // Ali drew 4
    }

    test::section("draw, then play or pass; CLASH");
    {
        GameEngine e;
        threePlayers(e);
        e.startScenario({{N(1, CardColor::Blue, 2), N(2, CardColor::Blue, 5)},
                         {N(4, CardColor::Blue, 1), N(5, CardColor::Blue, 5)},
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7)}},
                        N(100, CardColor::Red, 3), {N(60, CardColor::Red, 9)});
        CHECK(ComputerPlayer::playTurn(e, BotLevel::Normal).ok);                 // draws Red 9
        CHECK(e.handCount(1) == 3 && e.currentPlayerId() == 1);
        CHECK(ComputerPlayer::playTurn(e, BotLevel::Normal).ok);                 // plays it
        CHECK(e.handCount(1) == 2 && e.currentPlayerId() == 2);

        GameEngine c;
        threePlayers(c);
        c.startScenario({{N(1, CardColor::Red, 2), N(2, CardColor::Blue, 5)},
                         {N(4, CardColor::Blue, 1), N(5, CardColor::Blue, 5)},
                         {N(6, CardColor::Blue, 6), N(7, CardColor::Blue, 7)}},
                        N(100, CardColor::Red, 3), pile);
        CHECK(ComputerPlayer::playTurn(c, BotLevel::Normal).ok);                 // 2 cards -> calls CLASH
        CHECK(c.clashPendingPlayerId() != 1);
        CHECK(c.history().tail()->prev->record.action == "CLASH");
    }

    test::section("300 full matches: bots always finish; Normal beats Easy");
    {
        int normalWins = 0, easyWins = 0, unfinished = 0;
        for (unsigned int seed = 1; seed <= 300; seed++) {
            GameEngine e;
            e.addPlayer(1, "N1", true);
            e.addPlayer(2, "E1", true);
            e.addPlayer(3, "N2", true);
            e.addPlayer(4, "E2", true);
            e.startMatch(seed);
            int actions = 0;
            while (e.phase() == GamePhase::Playing && actions < 3000) {
                int id = e.currentPlayerId();
                BotLevel level = (id % 2 == 1) ? BotLevel::Normal : BotLevel::Easy;
                ComputerPlayer::playTurn(e, level, actions);
                actions++;
            }
            if (e.phase() != GamePhase::Finished) {
                unfinished++;
            } else if (e.winnerId() % 2 == 1) {
                normalWins++;
            } else {
                easyWins++;
            }
        }
        std::cout << "  Normal won " << normalWins << ", Easy won " << easyWins << " of 300\n";
        CHECK(unfinished == 0);
        CHECK(normalWins > easyWins);
    }

    return test::finish("ComputerPlayer");
}
