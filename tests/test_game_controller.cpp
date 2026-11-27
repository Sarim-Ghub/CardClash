// Tests for GameController: the layer between the GUI and the engine.
// Runs without any window (QCoreApplication only).

#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QEventLoop>
#include <QTimer>

#include "TestFramework.h"
#include "../src/controllers/GameController.h"
#include "../src/engine/SampleMatch.h"

static void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

// Plays one turn for the viewer through the controller, like button clicks.
static void playViewerTurn(GameController& c)
{
    const GameEngine& e = c.engine();
    int me = c.viewerId();
    std::vector<int> playable = e.playableCardIds(me);
    if (!playable.empty()) {
        if (e.handCount(me) == 2) {
            c.callClash(me);
        }
        const Card* card = e.handOf(me)->searchById(playable.front());
        c.playCard(playable.front(),
                   card->isWild() ? SampleMatch::favouriteColor(*e.handOf(me)) : CardColor::Wild);
    } else if (e.canPass(me)) {
        c.passTurn();
    } else {
        c.drawCard();
    }
}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    // Keep test matches out of the real Match History folder.
    QStandardPaths::setTestModeEnabled(true);
    AppSettings settings;
    settings.turnSeconds = 0;
    settings.reducedMotion = true;

    test::section("setup validation");
    {
        GameController c;
        c.setSettings(settings);
        QString error;
        CHECK(!c.startLocalMatch({{"Ali", false}}, error));                       // 1 player
        CHECK(!error.isEmpty());
        CHECK(!c.startLocalMatch({{"Bot1", true}, {"Bot2", true}}, error));       // no human
        CHECK(!c.startLocalMatch({{"Ali", false}, {"Ali", false}}, error));       // duplicate
        CHECK(!c.startLocalMatch({{"Ali", false}, {"  ", false}}, error));        // empty
        CHECK(!c.hasMatch());
        CHECK(c.startLocalMatch({{"Ali", false}, {"Sara", false}}, error));
        CHECK(c.hasMatch() && c.engine().phase() == GamePhase::Playing);
    }

    test::section("hot-seat handover hides the next hand until confirmed");
    {
        GameController c;
        c.setSettings(settings);
        int handovers = 0;
        QObject::connect(&c, &GameController::handoverRequired, [&handovers](const QString&) {
            handovers++;
        });
        QString error;
        c.startLocalMatch({{"Ali", false}, {"Sara", false}, {"Hamza", false}}, error);
        if (c.isHandoverPending()) {                   // first card may skip seat 1
            c.confirmHandover();
        }
        int first = c.viewerId();
        CHECK(c.isViewersTurn());
        // Drawing a playable card keeps the turn, so act until the turn moves on.
        for (int tries = 0; tries < 4 && c.engine().currentPlayerId() == first; tries++) {
            playViewerTurn(c);
        }
        if (c.engine().currentPlayerId() != first) {
            CHECK(c.isHandoverPending());
            CHECK(!c.isViewersTurn());                 // cards hidden, actions blocked
            int before = c.engine().handCount(c.viewerId());
            c.drawCard();                              // rejected during handover
            CHECK(c.engine().handCount(c.viewerId()) == before);
            c.confirmHandover();
            CHECK(c.isViewersTurn());
        }
        CHECK(handovers >= 1);
    }

    test::section("out-of-turn actions are rejected by the controller");
    {
        GameController c;
        c.setSettings(settings);
        QString error;
        c.startLocalMatch({{"Ali", false}, {"Bot", true}}, error);
        // Wait for the computer if it starts.
        for (int i = 0; i < 20 && !c.isViewersTurn(); i++) wait(100);
        CHECK(c.isViewersTurn());
        c.setPaused(true);
        int before = c.engine().handCount(c.viewerId());
        c.drawCard();                                  // paused: rejected
        CHECK(c.engine().handCount(c.viewerId()) == before);
        c.setPaused(false);
    }

    test::section("full match against a computer finishes, rematch keeps scores");
    {
        GameController c;
        c.setSettings(settings);
        int finished = 0;
        QObject::connect(&c, &GameController::matchFinished, [&finished]() { finished++; });
        QString error;
        CHECK(c.startLocalMatch({{"Ali", false}, {"Bot", true}, {"Bot 2", true}}, error));
        for (int step = 0; step < 3000 && c.engine().phase() == GamePhase::Playing; step++) {
            if (c.isViewersTurn()) {
                playViewerTurn(c);
            } else {
                wait(20);
            }
        }
        CHECK(c.engine().phase() == GamePhase::Finished);
        CHECK(finished >= 1);
        int winner = c.engine().winnerId();
        CHECK(winner >= 1 && winner <= 3);
        int score = c.engine().players().searchPlayer(winner)->player.score;
        c.rematch();
        CHECK(c.engine().phase() == GamePhase::Playing);
        CHECK(c.engine().players().searchPlayer(winner)->player.score == score);
        c.endMatch();
    }

    test::section("match history: finished and abandoned matches saved as JSON");
    {
        QTemporaryDir temp;
        CHECK(temp.isValid());
        GameController c;
        c.setSettings(settings);
        c.setHistoryFolder(temp.path());
        QString error;
        c.startLocalMatch({{"Ali", false}, {"Bot", true}}, error);
        for (int step = 0; step < 3000 && c.engine().phase() == GamePhase::Playing; step++) {
            if (c.isViewersTurn()) playViewerTurn(c); else wait(20);
        }
        CHECK(!c.lastSavedMatch().isEmpty());
        int finishedMoves = c.engine().history().size();

        // Start another match and leave it early -> "Abandoned"
        c.startLocalMatch({{"Ali", false}, {"Sara", false}}, error);
        if (c.isHandoverPending()) c.confirmHandover();
        playViewerTurn(c);
        c.endMatch();

        QList<SavedMatch> saved = MatchHistoryStore::loadAll(temp.path());
        CHECK(saved.size() == 2);
        bool hasFinished = false, hasAbandoned = false;
        for (const SavedMatch& m : saved) {
            if (m.result == "Finished") {
                hasFinished = true;
                CHECK(!m.winnerName.isEmpty());
                CHECK(static_cast<int>(m.moves.size()) == finishedMoves);
                CHECK(m.players.size() == 2);
                // Moves come back in order and can rebuild a doubly linked list
                DoublyLinkedList rebuilt;
                bool allAppended = true;
                for (const MoveRecord& r : m.moves) allAppended = allAppended && rebuilt.append(r);
                CHECK(allAppended && rebuilt.size() == finishedMoves);
                CHECK(rebuilt.head()->record.action == "START" && rebuilt.tail()->record.action == "WIN");
            }
            if (m.result == "Abandoned") {
                hasAbandoned = true;
                CHECK(m.winnerName.isEmpty());
            }
        }
        CHECK(hasFinished && hasAbandoned);

        // A damaged file is skipped instead of crashing
        QFile bad(temp.path() + "/match_99999999_broken.json");
        bad.open(QIODevice::WriteOnly);
        bad.write("{ not json");
        bad.close();
        CHECK(MatchHistoryStore::loadAll(temp.path()).size() == 2);
        CHECK(MatchHistoryStore::remove(saved.first().fileName));
        CHECK(MatchHistoryStore::loadAll(temp.path()).size() == 1);
    }

    return test::finish("GameController");
}
