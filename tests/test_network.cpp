// Tests for LAN play (Phase 5). Everything runs in ONE process on localhost:
// a NetworkHost and several NetworkClients talk through real TCP sockets.
// Runs without any window (QCoreApplication only).

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTimer>
#include <functional>

#include "TestFramework.h"
#include "../src/controllers/GameController.h"
#include "../src/engine/SampleMatch.h"
#include "../src/network/NetworkClient.h"
#include "../src/network/NetworkHost.h"
#include "../src/network/Protocol.h"

static void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

// Runs the event loop until 'done' is true or the time is up.
static bool waitFor(const std::function<bool()>& done, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (!done() && timer.elapsed() < timeoutMs) {
        wait(5);
    }
    return done();
}

static bool sameIds(const SinglyLinkedList* a, const SinglyLinkedList* b)
{
    if (a == nullptr || b == nullptr || a->count() != b->count()) {
        return false;
    }
    for (const CardNode* n = a->head(); n != nullptr; n = n->next) {
        if (!b->contains(n->card.id)) {
            return false;
        }
    }
    return true;
}

// One turn for the controller's own player (same as clicking the buttons).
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
    QStandardPaths::setTestModeEnabled(true);

    // ------------------------------------------------------------------
    test::section("table views hide other players' cards");
    {
        GameEngine host;
        host.addPlayer(1, "Host");
        host.addPlayer(2, "Ali");
        host.addPlayer(3, "Sara");
        CHECK(host.startMatch(77).ok);
        TableView view = host.makeView(2, 0);
        CHECK(view.players.size() == 3);
        bool ownVisible = false, othersHidden = true;
        for (const PlayerView& p : view.players) {
            CHECK(p.handCount == host.handCount(p.id));
            if (p.id == 2) {
                ownVisible = p.handVisible && static_cast<int>(p.hand.size()) == host.handCount(2);
            } else {
                othersHidden = othersHidden && !p.handVisible && p.hand.empty();
            }
        }
        CHECK(ownVisible);
        CHECK(othersHidden);
        CHECK(view.drawCount == host.drawPile().size());
        CHECK(view.historyReset && static_cast<int>(view.newHistory.size()) == host.history().size());
        // Replay snapshots: Ali's cards are shown, the others are "?"
        std::string snap = view.newHistory.back().stateSnapshot;
        Card hostCard;
        host.handOf(1)->cardAt(0, hostCard);
        CHECK(snap.find("Host:[?") != std::string::npos);
        CHECK(snap.find("Sara:[?") != std::string::npos);
        CHECK(snap.find("Ali:[?") == std::string::npos);

        // A mirror engine shows the same table
        GameEngine mirror;
        CHECK(mirror.applyView(view).ok);
        CHECK(mirror.isMirror());
        CHECK(sameIds(mirror.handOf(2), host.handOf(2)));
        CHECK(mirror.handCount(1) == host.handCount(1) && mirror.handCount(3) == host.handCount(3));
        CHECK(mirror.handOf(1)->head()->card.id >= 100000);      // placeholder, not a real card
        CHECK(mirror.drawPile().size() == host.drawPile().size());
        CHECK(mirror.currentPlayerId() == host.currentPlayerId());
        CHECK(mirror.history().size() == host.history().size());
        CHECK(mirror.players().checkIntegrity());
        CHECK(!mirror.drawCard(mirror.currentPlayerId()).ok);    // the host decides, not the mirror

        // Next update sends only the new history moves
        int sent = host.history().size();
        int current = host.currentPlayerId();
        std::vector<int> playable = host.playableCardIds(current);
        if (!playable.empty()) {
            host.playCard(current, playable.front(), CardColor::Red);
        } else {
            host.drawCard(current);
        }
        TableView next = host.makeView(2, sent);
        CHECK(!next.historyReset);
        CHECK(static_cast<int>(next.newHistory.size()) == host.history().size() - sent);
        CHECK(mirror.applyView(next).ok);
        CHECK(mirror.history().size() == host.history().size());
        CHECK(mirror.handCount(current) == host.handCount(current));
        Card top1, top2;
        host.topCard(top1);
        mirror.topCard(top2);
        CHECK(top1.id == top2.id);
        // A non-mirror engine that is already playing refuses to become a mirror
        CHECK(!host.applyView(next).ok);
    }

    // ------------------------------------------------------------------
    test::section("protocol framing and validation");
    {
        QByteArray buffer = Protocol::encode(QJsonObject{{"type", "a"}}) + "{not json}\n"
                            + Protocol::encode(QJsonObject{{"type", "b"}}) + "{\"type\":\"c\"";
        QList<QJsonObject> messages;
        int bad = 0;
        CHECK(Protocol::takeMessages(buffer, messages, bad));
        CHECK(messages.size() == 2 && bad == 1);
        CHECK(buffer == "{\"type\":\"c\"");                // incomplete line waits for the rest
        QByteArray huge(Protocol::MAX_LINE_BYTES + 10, 'x');
        CHECK(!Protocol::takeMessages(huge, messages, bad));

        QString error;
        CHECK(Protocol::cleanName("  Ali  ", error) == "Ali");
        CHECK(Protocol::cleanName("A|B", error).isEmpty());
        CHECK(Protocol::cleanName("", error).isEmpty());
        CHECK(Protocol::cleanName("ABCDEFGHIJKLMNOPQ", error).isEmpty());
        CHECK(Protocol::makeRoomCode().size() == 6);

        Card card;
        CHECK(Protocol::cardFromJson(Protocol::cardToJson(Card(5, CardColor::Blue, CardType::Number, 4)), card));
        CHECK(card.id == 5 && card.number == 4);
        CHECK(!Protocol::cardFromJson(QJsonObject{{"id", 5}, {"c", 9}, {"t", 0}, {"n", 4}}, card));
        CHECK(!Protocol::cardFromJson(QJsonObject{{"id", 500}, {"c", 0}, {"t", 0}, {"n", 4}}, card));

        GameEngine e;
        e.addPlayer(1, "A");
        e.addPlayer(2, "B");
        e.startMatch(3);
        TableView v = e.makeView(1, 0);
        TableView back;
        CHECK(Protocol::viewFromJson(Protocol::viewToJson(v), back));
        CHECK(back.players.size() == 2 && back.players[0].hand.size() == v.players[0].hand.size());
        CHECK(back.newHistory.size() == v.newHistory.size() && back.drawCount == v.drawCount);
        QJsonObject broken = Protocol::viewToJson(v);
        broken["draw"] = -5;
        CHECK(!Protocol::viewFromJson(broken, back));
    }

    // ------------------------------------------------------------------
    test::section("lobby: join, names, ready, full room, waiting queue, kick");
    {
        NetworkHost host;
        QString error;
        CHECK(host.start("Host", 0, error, false));
        quint16 port = host.port();
        CHECK(port != 0 && host.roomCode().size() == 6);

        NetworkClient ali, sara, copy;
        ali.connectToRoom("127.0.0.1", port, "Ali");
        CHECK(waitFor([&]() { return ali.playerId() != -1; }));
        sara.connectToRoom("127.0.0.1", port, "Sara");
        CHECK(waitFor([&]() { return sara.playerId() != -1; }));
        CHECK(host.seats().size() == 3);

        QString rejectReason;
        QObject::connect(&copy, &NetworkClient::rejected, [&](const QString& r) { rejectReason = r; });
        copy.connectToRoom("127.0.0.1", port, "ali");                // same name, other case
        CHECK(waitFor([&]() { return !rejectReason.isEmpty(); }));
        CHECK(host.seats().size() == 3);

        CHECK(!host.canStart(error));                                 // nobody is ready
        ali.setReady(true);
        sara.setReady(true);
        CHECK(waitFor([&]() { return host.canStart(error); }));
        CHECK(waitFor([&]() { return ali.lobby().seats.size() == 3 && ali.lobby().seats[2].ready; }));

        // The same message id twice: the host applies it only once.
        QJsonObject notReady{{"type", "ready"}, {"ready", false}, {"msgId", ali.lastMsgId()}};
        ali.sendRaw(notReady, true);
        wait(150);
        CHECK(host.canStart(error));                                  // still ready

        CHECK(host.addComputer(error));
        CHECK(host.seats().size() == 4);
        CHECK(!host.addComputer(error));                              // full

        NetworkClient zoya;
        int queuedAt = 0;
        QObject::connect(&zoya, &NetworkClient::queued, [&](int pos, const QString&) { queuedAt = pos; });
        zoya.connectToRoom("127.0.0.1", port, "Zoya");
        CHECK(waitFor([&]() { return queuedAt == 1; }));
        CHECK(zoya.isWaiting());
        CHECK(host.waitingQueue().size() == 1);
        CHECK(waitFor([&]() { return ali.lobby().waiting.size() == 1; }));

        // Removing the computer frees a seat: the queue's front player moves in.
        int computerId = host.seats().last().id;
        CHECK(host.removeSeat(computerId, error));
        CHECK(waitFor([&]() { return !zoya.isWaiting() && zoya.playerId() != -1; }));
        CHECK(host.waitingQueue().isEmpty());
        CHECK(host.seats().size() == 4);
        CHECK(!host.removeSeat(1, error));                            // host stays

        // Kick a player
        QString saraLost;
        QObject::connect(&sara, &NetworkClient::connectionLost, [&](const QString& r) { saraLost = r; });
        CHECK(host.removeSeat(sara.playerId(), error));
        CHECK(waitFor([&]() { return !saraLost.isEmpty(); }));
        CHECK(host.seats().size() == 3);

        // A player who leaves frees the seat
        zoya.leave();
        CHECK(waitFor([&]() { return host.seats().size() == 2; }));

        // Wrong address -> clear error, no crash
        NetworkClient lost;
        QString lostReason;
        QObject::connect(&lost, &NetworkClient::connectionLost, [&](const QString& r) { lostReason = r; });
        lost.connectToRoom("127.0.0.1", 1, "Nobody");
        // Windows waits about 2-4 seconds before it refuses a local connection.
        CHECK(waitFor([&]() { return !lostReason.isEmpty(); }, 10000));

        host.close();
    }

    // ------------------------------------------------------------------
    test::section("full LAN match: host + 2 clients, private hands, illegal moves");
    {
        AppSettings settings;
        settings.turnSeconds = 0;
        settings.reducedMotion = true;

        NetworkHost host;
        QString error;
        CHECK(host.start("Host", 0, error, false));
        NetworkClient netAli, netSara;
        netAli.connectToRoom("127.0.0.1", host.port(), "Ali");
        netSara.connectToRoom("127.0.0.1", host.port(), "Sara");
        CHECK(waitFor([&]() { return netAli.playerId() != -1 && netSara.playerId() != -1; }));
        netAli.setReady(true);
        netSara.setReady(true);
        CHECK(waitFor([&]() { return host.canStart(error); }));

        GameController hostC, aliC, saraC;
        hostC.setSettings(settings);
        aliC.joinAsClient(&netAli);
        saraC.joinAsClient(&netSara);
        int aliStarted = 0, aliFinished = 0, saraFinished = 0;
        QObject::connect(&aliC, &GameController::matchStarted, [&]() { aliStarted++; });
        QObject::connect(&aliC, &GameController::matchFinished, [&]() { aliFinished++; });
        QObject::connect(&saraC, &GameController::matchFinished, [&]() { saraFinished++; });
        QString aliNotice;
        QObject::connect(&aliC, &GameController::notify, [&](const QString& t, bool) { aliNotice = t; });

        CHECK(hostC.startHostMatch(&host, error));
        CHECK(hostC.mode() == MatchMode::Host && aliC.mode() == MatchMode::Client);
        CHECK(waitFor([&]() { return aliC.hasMatch() && saraC.hasMatch(); }));
        CHECK(aliStarted == 1);
        int aliId = netAli.playerId();
        int saraId = netSara.playerId();
        CHECK(sameIds(aliC.engine().handOf(aliId), hostC.engine().handOf(aliId)));
        CHECK(!aliC.isViewersTurn() || hostC.engine().currentPlayerId() == aliId);

        // A client tries a card it does not own -> host refuses, nothing changes
        waitFor([&]() { return aliC.isViewersTurn() || hostC.isViewersTurn() || saraC.isViewersTurn(); });
        int historyBefore = hostC.engine().history().size();
        const CardNode* saraCard = hostC.engine().handOf(saraId)->head();
        netAli.sendPlay(saraCard->card.id, 0);
        wait(200);
        CHECK(hostC.engine().history().size() == historyBefore);
        CHECK(hostC.engine().handOf(saraId)->contains(saraCard->card.id));

        // Play the whole match; check privacy on every update.
        bool privacyOk = true, mirrorOk = true;
        auto checkClient = [&](GameController& c, int me) {
            if (!c.hasMatch() || c.engine().phase() != GamePhase::Playing) {
                return;
            }
            for (const PlayerNode* n = c.engine().players().head(); ; n = n->next) {
                if (n->player.id != me) {
                    for (const CardNode* k = n->hand->head(); k != nullptr; k = k->next) {
                        privacyOk = privacyOk && k->card.id >= 100000;
                    }
                }
                if (n == c.engine().players().tail()) {
                    break;
                }
            }
        };
        QObject::connect(&aliC, &GameController::stateChanged, [&]() { checkClient(aliC, aliId); });
        QObject::connect(&saraC, &GameController::stateChanged, [&]() { checkClient(saraC, saraId); });

        int steps = 0;
        while (hostC.engine().phase() == GamePhase::Playing && steps < 2000) {
            steps++;
            int before = hostC.engine().history().size();
            if (hostC.isViewersTurn()) {
                playViewerTurn(hostC);
            } else if (aliC.isViewersTurn()) {
                playViewerTurn(aliC);
            } else if (saraC.isViewersTurn()) {
                playViewerTurn(saraC);
            }
            // wait until both clients have the host's latest table
            waitFor([&]() {
                int n = hostC.engine().history().size();
                return aliC.engine().history().size() == n && saraC.engine().history().size() == n
                       && n > before;
            }, 1000);
            mirrorOk = mirrorOk && sameIds(aliC.engine().handOf(aliId), hostC.engine().handOf(aliId))
                       && sameIds(saraC.engine().handOf(saraId), hostC.engine().handOf(saraId));
        }
        CHECK(hostC.engine().phase() == GamePhase::Finished);
        CHECK(privacyOk);
        CHECK(mirrorOk);
        CHECK(waitFor([&]() { return aliFinished == 1 && saraFinished == 1; }));
        CHECK(aliC.engine().winnerId() == hostC.engine().winnerId());
        CHECK(aliC.engine().history().size() == hostC.engine().history().size());
        // After the match every hand is shown (for the score), with real cards
        for (const PlayerNode* n = aliC.engine().players().head(); ; n = n->next) {
            CHECK(sameIds(n->hand, hostC.engine().handOf(n->player.id)));
            if (n == aliC.engine().players().tail()) {
                break;
            }
        }
        CHECK(!hostC.lastSavedMatch().isEmpty());             // host keeps the history file

        // Rematch: only the host can start it; clients follow automatically
        aliC.rematch();
        CHECK(aliNotice.contains("Only the host"));
        hostC.rematch();
        CHECK(waitFor([&]() { return aliStarted == 2 && aliC.engine().phase() == GamePhase::Playing; }));
        CHECK(aliC.engine().history().size() == hostC.engine().history().size());

        // ---- disconnect and reconnect with the token ----
        int reconnects = 0;
        QObject::connect(&netSara, &NetworkClient::joined, [&](int, bool again) { if (again) reconnects++; });
        netSara.simulateNetworkDrop();
        CHECK(waitFor([&]() {
            const PlayerNode* n = hostC.engine().players().searchPlayer(saraId);
            return n && n->player.status == PlayerStatus::Disconnected;
        }));
        CHECK(hostC.engine().currentPlayerId() != saraId);          // her turns are skipped
        CHECK(waitFor([&]() { return reconnects == 1; }, 6000));
        CHECK(waitFor([&]() {
            const PlayerNode* n = hostC.engine().players().searchPlayer(saraId);
            return n && n->player.status == PlayerStatus::Active
                   && saraC.engine().history().size() == hostC.engine().history().size();
        }));
        CHECK(netSara.playerId() == saraId);                         // same seat
        CHECK(sameIds(saraC.engine().handOf(saraId), hostC.engine().handOf(saraId)));

        // ---- the host closes the room ----
        QString closedReason;
        QObject::connect(&aliC, &GameController::networkClosed, [&](const QString& r) { closedReason = r; });
        hostC.endMatch();
        hostC.leaveNetwork();
        host.close();
        CHECK(waitFor([&]() { return !closedReason.isEmpty(); }));
        CHECK(closedReason.contains("closed"));
    }

    return test::finish("Network");
}
