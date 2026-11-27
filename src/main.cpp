// main.cpp
// Starts the CardClash application.
//
// Optional:  CardClash --screenshots <folder>
// opens every screen, plays a short match automatically and saves a PNG of
// each screen into <folder>. Used to produce the report screenshots.

#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QScreen>
#include <QStyleFactory>
#include <QPushButton>
#include <QTabWidget>
#include <QEventLoop>
#include <QTimer>

#include "engine/SampleMatch.h"
#include "ui/DataStructureInspector.h"
#include "network/NetworkHost.h"
#include "ui/MainWindow.h"
#include "ui/ReplayDialog.h"
#include "ui/SandboxWindow.h"
#include "ui/Theme.h"

namespace {

void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

void save(MainWindow& window, const QString& folder, const QString& name)
{
    wait(250);
    window.grab().save(folder + "/" + name + ".png");
}

template <typename T>
T* findWindow()
{
    for (QWidget* w : QApplication::topLevelWidgets()) {
        if (auto* found = qobject_cast<T*>(w)) {
            if (found->isVisible()) {
                return found;
            }
        }
    }
    return nullptr;
}

void clickButton(QWidget* window, const QString& text, int times = 1)
{
    for (QPushButton* b : window->findChildren<QPushButton*>()) {
        if (b->text() == text) {
            for (int i = 0; i < times; i++) {
                b->click();
            }
            return;
        }
    }
}

void saveTabs(QWidget* window, const QString& folder, const QString& prefix, const QList<int>& tabs)
{
    QTabWidget* tabWidget = window->findChild<QTabWidget*>();
    for (int index : tabs) {
        tabWidget->setCurrentIndex(index);
        wait(250);
        window->grab().save(folder + "/" + prefix + QString::number(index + 1) + ".png");
    }
}

// Plays the human seat with the same simple strategy as the computer players,
// but through the controller, exactly like button clicks would.
void playHumanTurn(GameController* c)
{
    const GameEngine& e = c->engine();
    int me = c->viewerId();
    std::vector<int> playable = e.playableCardIds(me);
    if (!playable.empty()) {
        if (e.handCount(me) == 2) {
            c->callClash(me);
        }
        const Card* card = e.handOf(me)->searchById(playable.front());
        CardColor color = card->isWild() ? SampleMatch::favouriteColor(*e.handOf(me)) : CardColor::Wild;
        c->playCard(playable.front(), color);
    } else if (e.canPass(me)) {
        c->passTurn();
    } else {
        c->drawCard();
    }
}

int runScreenshotTour(MainWindow& window, const QString& folder)
{
    QDir().mkpath(folder);
    GameController* c = window.controller();
    AppSettings s = c->settings();
    s.reducedMotion = true;          // faster computer turns
    s.turnSeconds = 30;
    c->setSettings(s);

    window.showMenu();
    save(window, folder, "01_main_menu");
    window.showSetup(true);
    save(window, folder, "02_local_setup");
    window.showSettings();
    save(window, folder, "03_settings");
    window.showHowToPlay();
    save(window, folder, "04_how_to_play");

    // Hot-seat match with three humans -> handover screen
    QList<SeatConfig> hotSeat = {{"Ali", false}, {"Sara", false}, {"Hamza", false}};
    window.startMatch(hotSeat);
    wait(300);
    if (c->isHandoverPending()) {
        c->confirmHandover();
        window.showTable();
    }
    // Drawing a playable card keeps the same player's turn, so try a few times.
    for (int tries = 0; tries < 4 && !c->isHandoverPending(); tries++) {
        playHumanTurn(c);
        wait(300);
    }
    if (c->isHandoverPending()) {
        save(window, folder, "06_handover");
    }

    // Quick match: one human against two computer players, played to the end
    QList<SeatConfig> quick = {{"Sarim", false}, {"Nova", true}, {"Orion", true}};
    window.startMatch(quick);
    wait(400);
    save(window, folder, "05_game_table");
    bool savedMidGame = false;
    for (int step = 0; step < 600 && c->engine().phase() == GamePhase::Playing; step++) {
        if (c->isViewersTurn()) {
            if (!savedMidGame && c->engine().stats().totalTurns >= 8) {
                window.showTable();
                save(window, folder, "07_game_table_mid_match");
                // Open the slide-out history panel, take a picture, close it again
                for (QPushButton* b : window.findChildren<QPushButton*>()) {
                    if (b->text() == "History" && b->isVisible()) {
                        b->setChecked(true);
                        wait(500);
                        save(window, folder, "07b_game_table_history");
                        b->setChecked(false);
                        wait(400);
                        break;
                    }
                }
                savedMidGame = true;
                // Match-mode inspector (private: only the viewer's own hand)
                c->setPaused(true);
                window.openInspector(false);
                if (auto* inspector = findWindow<DataStructureInspector>()) {
                    inspector->resize(1200, 760);
                    saveTabs(inspector, folder, "09_inspector_match_tab", {0, 1, 2, 3});
                    inspector->close();
                }
                c->setPaused(false);
            }
            playHumanTurn(c);
            wait(80);
        } else {
            wait(550);           // let the computer timer fire
        }
    }
    wait(900);
    save(window, folder, "08_results");

    // Replay of the finished match
    {
        ReplayDialog replay(c->engine().history().toVectorForward(), "last match", &window);
        replay.show();
        clickButton(&replay, QString::fromUtf8("Next  \u25B6"), 6);
        wait(250);
        replay.grab().save(folder + "/10_replay.png");
    }

    window.showMatchHistory();
    save(window, folder, "11_match_history");

    // Offline demo inspector after 14 turns of the sample match
    window.openInspector(true);
    if (auto* demo = findWindow<DataStructureInspector>()) {
        demo->resize(1200, 760);
        clickButton(demo, "Play next turn", 14);
        saveTabs(demo, folder, "12_inspector_demo_tab", {0, 1, 2, 3, 4});
        demo->close();
    }

    // Academic sandbox: a few operations, then every tab
    window.openSandbox();
    if (auto* sandbox = findWindow<SandboxWindow>()) {
        sandbox->resize(1200, 760);
        clickButton(sandbox, "Insert at end");
        clickButton(sandbox, "Display");
        saveTabs(sandbox, folder, "13_sandbox_tab", {0, 1, 2, 3, 4});
        sandbox->close();
    }

    // Bluetooth page (shows the real adapter state of this computer)
    window.showBluetooth();
    save(window, folder, "20_bluetooth");

    // LAN: open a room here, and a second window on this computer joins it.
    window.showLan(true);
    save(window, folder, "14_lan_create_room");
    if (window.openRoom(c->settings().profileName, 0)) {
        NetworkHost* host = window.networkHost();
        MainWindow guest;
        guest.resize(1280, 800);
        guest.show();
        guest.showLan(false);
        wait(1800);                                    // room search
        save(guest, folder, "15_lan_join_room");
        guest.joinRoom("Ali", "127.0.0.1", host->port());
        wait(600);
        clickButton(&guest, "I'm Ready");
        QString error;
        host->addComputer(error);
        wait(400);
        save(window, folder, "16_lan_lobby_host");
        save(guest, folder, "17_lan_lobby_guest");

        window.startLanMatch();
        wait(800);
        for (int step = 0; step < 12; step++) {
            if (window.controller()->isViewersTurn()) {
                playHumanTurn(window.controller());
            } else if (guest.controller()->isViewersTurn()) {
                playHumanTurn(guest.controller());
            }
            wait(700);
        }
        save(window, folder, "18_lan_table_host");
        save(guest, folder, "19_lan_table_guest");
        guest.controller()->endMatch();
        guest.leaveNetwork();                          // guest leaves first, quietly
        wait(300);
        window.controller()->endMatch();
        window.leaveNetwork();
    }
    return 0;
}

}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("CardClash");
    QApplication::setOrganizationName("CardClash");
    QApplication::setWindowIcon(QIcon(":/icons/cardclash_256.png"));   // title bar + taskbar
    // Use the same "Fusion" style on every system. The new Windows 11 style
    // does not draw combo boxes properly together with our style sheet.
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    Theme::applyPalette();
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window;
    // Start at 1280 x 800, but never bigger than the screen. A laptop with
    // Windows display scaling (for example 150%) may have only 720 pixels.
    QSize startSize(1280, 800);
    if (QScreen* screen = QGuiApplication::primaryScreen())
        startSize = startSize.boundedTo(screen->availableGeometry().size() - QSize(16, 40));
    window.resize(startSize);
    window.show();

    QStringList args = app.arguments();
    int index = args.indexOf("--screenshots");
    if (index >= 0 && index + 1 < args.size()) {
        int result = runScreenshotTour(window, args[index + 1]);
        window.controller()->endMatch();
        return result;
    }
    return app.exec();
}
