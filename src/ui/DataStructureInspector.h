// DataStructureInspector.h
// Window that draws the REAL data structures behind the game:
//   hand (singly linked list), history (doubly), players (circular),
//   draw / discard piles (stacks) and the waiting queue.
//
// Two modes:
//   Match mode - shows the running match. Only the viewer's own hand is
//                shown and the draw pile stays face down (private cards).
//   Demo mode  - offline: runs its own deterministic sample match where
//                every structure is fully visible, one step at a time.

#ifndef CARDCLASH_DATASTRUCTUREINSPECTOR_H
#define CARDCLASH_DATASTRUCTUREINSPECTOR_H

#include <QWidget>

#include "../controllers/GameController.h"
#include "../datastructures/PlayerQueue.h"

class QComboBox;
class QLabel;
class QPushButton;
class QTabWidget;
class StructureCanvas;

class DataStructureInspector : public QWidget {
    Q_OBJECT

public:
    // controller != nullptr -> match mode, nullptr -> demo mode.
    explicit DataStructureInspector(GameController* controller, QWidget* parent = nullptr);
    ~DataStructureInspector() override;

public slots:
    void refresh();

private:
    GameController* controller_;   // match mode
    GameEngine* demoEngine_;       // demo mode (owned)
    PlayerQueue demoQueue_;        // demo waiting queue
    int demoSteps_;

    QLabel* modeLabel_;
    QLabel* lastActionLabel_;
    QTabWidget* tabs_;
    QLabel* handInfo_;
    QLabel* historyInfo_;
    QLabel* playersInfo_;
    QLabel* pilesInfo_;
    QLabel* queueInfo_;
    StructureCanvas* handCanvas_;
    StructureCanvas* historyCanvas_;
    StructureCanvas* playersCanvas_;
    StructureCanvas* drawCanvas_;
    StructureCanvas* discardCanvas_;
    StructureCanvas* queueCanvas_;
    QComboBox* handOwner_;         // demo: whose hand to inspect
    QPushButton* stepButton_;

    const GameEngine* engine() const;
    void resetDemo();
    void stepDemo();
    QWidget* makeTab(QLabel*& info, StructureCanvas*& canvas);
};

#endif
