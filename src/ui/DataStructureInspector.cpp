// DataStructureInspector.cpp

#include "DataStructureInspector.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>

#include "../engine/SampleMatch.h"
#include "StructureCanvas.h"
#include "StructureVisuals.h"

namespace {
QScrollArea* wrap(StructureCanvas* canvas)
{
    auto* scroll = new QScrollArea;
    scroll->setWidget(canvas);
    scroll->setWidgetResizable(true);
    scroll->setStyleSheet("QScrollArea { background: #1B1E22; border: 1px solid #2C3035; border-radius: 12px; }");
    return scroll;
}

QString line(const QString& label, const QString& value)
{
    return "<b>" + label + ":</b> " + value + "<br>";
}
}

DataStructureInspector::DataStructureInspector(GameController* controller, QWidget* parent)
    : QWidget(parent, Qt::Window), controller_(controller), demoEngine_(nullptr), demoSteps_(0),
      handOwner_(nullptr), stepButton_(nullptr)
{
    setWindowTitle(controller_ ? "Data Structure Inspector" : "Data Structure Inspector (offline demo)");
    resize(1100, 720);
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);

    auto* header = new QHBoxLayout;
    auto* titleBox = new QVBoxLayout;
    auto* title = new QLabel("Data Structure Inspector");
    title->setObjectName("title");
    modeLabel_ = new QLabel;
    modeLabel_->setObjectName("subtitle");
    lastActionLabel_ = new QLabel;
    lastActionLabel_->setWordWrap(true);
    titleBox->addWidget(title);
    titleBox->addWidget(modeLabel_);
    titleBox->addWidget(lastActionLabel_);
    header->addLayout(titleBox, 1);

    if (controller_ == nullptr) {
        // Demo controls
        handOwner_ = new QComboBox;
        stepButton_ = new QPushButton("Play next turn");
        stepButton_->setObjectName("primary");
        auto* restart = new QPushButton("Restart demo");
        header->addWidget(new QLabel("Hand of"));
        header->addWidget(handOwner_);
        header->addWidget(restart);
        header->addWidget(stepButton_);
        connect(stepButton_, &QPushButton::clicked, this, &DataStructureInspector::stepDemo);
        connect(restart, &QPushButton::clicked, this, &DataStructureInspector::resetDemo);
        connect(handOwner_, &QComboBox::currentIndexChanged, this, &DataStructureInspector::refresh);
    }
    layout->addLayout(header);

    tabs_ = new QTabWidget;
    tabs_->setStyleSheet(
        "QTabWidget::pane { border: none; }"
        "QTabBar::tab { background: #22262A; color: #9AA39E; padding: 8px 16px; margin-right: 4px;"
        " border-top-left-radius: 8px; border-top-right-radius: 8px; }"
        "QTabBar::tab:selected { background: #34306A; color: #F2EDE4; }");
    tabs_->addTab(makeTab(handInfo_, handCanvas_), "Hand  ·  Singly linked list");
    tabs_->addTab(makeTab(historyInfo_, historyCanvas_), "History  ·  Doubly linked list");
    tabs_->addTab(makeTab(playersInfo_, playersCanvas_), "Players  ·  Circular linked list");

    // Piles tab: two stacks side by side
    auto* piles = new QWidget;
    auto* pilesLayout = new QVBoxLayout(piles);
    pilesInfo_ = new QLabel;
    pilesInfo_->setWordWrap(true);
    pilesInfo_->setTextFormat(Qt::RichText);
    pilesLayout->addWidget(pilesInfo_);
    auto* row = new QHBoxLayout;
    drawCanvas_ = new StructureCanvas;
    discardCanvas_ = new StructureCanvas;
    auto* drawBox = new QVBoxLayout;
    drawBox->addWidget(new QLabel("Draw pile (stack)"));
    drawBox->addWidget(wrap(drawCanvas_), 1);
    auto* discardBox = new QVBoxLayout;
    discardBox->addWidget(new QLabel("Discard pile (stack)"));
    discardBox->addWidget(wrap(discardCanvas_), 1);
    row->addLayout(drawBox);
    row->addLayout(discardBox);
    pilesLayout->addLayout(row, 1);
    tabs_->addTab(piles, "Piles  ·  Stacks");

    tabs_->addTab(makeTab(queueInfo_, queueCanvas_), "Waiting  ·  Queue");
    layout->addWidget(tabs_, 1);

    if (controller_ != nullptr) {
        modeLabel_->setText("Match mode: live view of the running match. Only your own hand is shown.");
        connect(controller_, &GameController::stateChanged, this, &DataStructureInspector::refresh);
        connect(controller_, &GameController::handoverRequired, this, &DataStructureInspector::refresh);
    } else {
        modeLabel_->setText("Offline demo: sample match (seed 2026). Every structure is fully visible.");
        resetDemo();
    }
    refresh();
}

DataStructureInspector::~DataStructureInspector()
{
    delete demoEngine_;
}

QWidget* DataStructureInspector::makeTab(QLabel*& info, StructureCanvas*& canvas)
{
    auto* tab = new QWidget;
    auto* layout = new QVBoxLayout(tab);
    info = new QLabel;
    info->setWordWrap(true);
    info->setTextFormat(Qt::RichText);
    canvas = new StructureCanvas;
    layout->addWidget(info);
    layout->addWidget(wrap(canvas), 1);
    return tab;
}

const GameEngine* DataStructureInspector::engine() const
{
    if (controller_ != nullptr) {
        return controller_->hasMatch() ? &controller_->engine() : nullptr;
    }
    return demoEngine_;
}

void DataStructureInspector::resetDemo()
{
    delete demoEngine_;
    demoEngine_ = new GameEngine();
    SampleMatch::addSamplePlayers(*demoEngine_);
    demoEngine_->startMatch(SampleMatch::DEFAULT_SEED);
    demoSteps_ = 0;

    demoQueue_.clear();
    demoQueue_.enqueue({5, "Bilal", "ROOM42"});
    demoQueue_.enqueue({6, "Ayesha", "ROOM42"});
    demoQueue_.enqueue({7, "Usman", "ROOM42"});

    if (handOwner_ != nullptr) {
        handOwner_->blockSignals(true);
        handOwner_->clear();
        for (const Player& p : demoEngine_->players().toVector()) {
            handOwner_->addItem(QString::fromStdString(p.name), p.id);
        }
        handOwner_->blockSignals(false);
    }
    if (stepButton_ != nullptr) {
        stepButton_->setEnabled(true);
    }
    refresh();
}

void DataStructureInspector::stepDemo()
{
    if (demoEngine_ == nullptr || demoEngine_->phase() != GamePhase::Playing) {
        return;
    }
    SampleMatch::playOneTurn(*demoEngine_);
    demoSteps_++;
    // Every 6 steps a waiting player joins the queue, every 9 the front one leaves,
    // so enqueue and dequeue can be seen too.
    if (demoSteps_ % 6 == 0) {
        demoQueue_.enqueue({100 + demoSteps_, "Guest " + std::to_string(demoSteps_), "ROOM42"});
    }
    if (demoSteps_ % 9 == 0) {
        WaitingPlayer w;
        demoQueue_.dequeue(w);
    }
    stepButton_->setEnabled(demoEngine_->phase() == GamePhase::Playing);
    // Follow the player whose hand changed most recently.
    int index = handOwner_->findData(demoEngine_->history().tail()->record.playerId);
    if (index >= 0) {
        handOwner_->setCurrentIndex(index);
    }
    refresh();
}

void DataStructureInspector::refresh()
{
    const GameEngine* e = engine();
    if (e == nullptr) {
        lastActionLabel_->setText("No match is running.");
        return;
    }
    bool demo = controller_ == nullptr;

    // ---- Last engine action (tail of the history list) ----
    const HistoryNode* last = e->history().tail();
    if (last != nullptr) {
        QString text = "Last move: #" + QString::number(last->record.moveId) + " "
                       + QString::fromStdString(last->record.playerName) + " "
                       + QString::fromStdString(last->record.action);
        if (!last->record.cardInfo.empty()) {
            text += " " + QString::fromStdString(last->record.cardInfo);
        }
        if (demo && e->phase() == GamePhase::Finished) {
            text += "   (demo match finished, press Restart demo)";
        }
        lastActionLabel_->setText(text);
    }

    // ---- Hand: singly linked list ----
    int ownerId = demo ? handOwner_->currentData().toInt() : controller_->viewerId();
    const SinglyLinkedList* hand = e->handOf(ownerId);
    bool hidden = !demo && controller_->isHandoverPending();
    if (hand != nullptr && !hidden) {
        handCanvas_->setStructure(StructureCanvas::Layout::Singly, StructureVisuals::hand(*hand),
                                  "Empty hand: head = tail = nullptr");
        handInfo_->setText(
            line("Owner", QString::fromStdString(e->players().searchPlayer(ownerId)->player.name))
            + line("Nodes", QString::number(hand->count()) + " (counted by traversal: "
                            + QString::number(hand->countByTraversal()) + ")")
            + line("Last operation", StructureVisuals::describe(hand->lastOperation()))
            + "<span style='color:#9AA39E'>Draw = insertAtEnd O(1) using the tail pointer · Play = "
              "deleteById O(n) · searchById / searchByColor / searchByType O(n) · updateCard O(n)</span>");
    } else {
        handCanvas_->setStructure(StructureCanvas::Layout::Singly, {},
                                  "Hidden until the next player confirms the handover");
        handInfo_->setText("Private hand hidden.");
    }

    // ---- History: doubly linked list ----
    const DoublyLinkedList& history = e->history();
    historyCanvas_->setStructure(StructureCanvas::Layout::Doubly,
                                 StructureVisuals::history(history, true), "No moves yet");
    historyInfo_->setText(
        line("Nodes", QString::number(history.size()))
        + line("Locked", history.isLocked() ? "yes (active match: append only)" : "no (finished)")
        + line("Last operation", StructureVisuals::describe(history.lastOperation()))
        + "<span style='color:#9AA39E'>append O(1) using tail · forward traversal uses next, backward "
          "uses prev · replay cursor moves O(1) per step · search O(n)</span>");

    // ---- Players: circular linked list ----
    const CircularLinkedList& players = e->players();
    playersCanvas_->setStructure(StructureCanvas::Layout::Circular, StructureVisuals::players(players),
                                 "No players", players.isClockwise());
    const PlayerNode* next = players.peekNext();
    playersInfo_->setText(
        line("Nodes", QString::number(players.size()) + " (" + QString::number(players.activeCount())
                      + " active)")
        + line("Current / next", QString::fromStdString(players.getCurrent() ? players.getCurrent()->player.name : "-")
                                 + "  &rarr;  " + QString::fromStdString(next ? next->player.name : "-"))
        + line("Circle intact (tail->next == head)", players.checkIntegrity() ? "yes" : "NO")
        + line("Last operation", StructureVisuals::describe(players.lastOperation()))
        + "<span style='color:#9AA39E'>moveToNext O(1) clockwise, O(n) counter-clockwise (walks to "
          "the predecessor) · skipNext = two moves · reverse O(1) flag · add/remove O(n)</span>");

    // ---- Piles: stacks ----
    // In a match the id of a drawn card would reveal which card it was
    // (ids follow the deck order), so it is hidden outside demo mode.
    OperationInfo drawOp = e->drawPile().lastOperation();
    if (!demo) {
        drawOp.highlightedId = -1;
    }
    drawCanvas_->setStructure(StructureCanvas::Layout::Stack,
                              StructureVisuals::stack(e->drawPile(), !demo), "Draw pile empty");
    discardCanvas_->setStructure(StructureCanvas::Layout::Stack,
                                 StructureVisuals::stack(e->discardPile(), false), "Discard pile empty");
    pilesInfo_->setText(
        line("Draw pile", QString::number(e->drawPile().size()) + " nodes · last: "
                          + StructureVisuals::describe(drawOp))
        + line("Discard pile", QString::number(e->discardPile().size()) + " nodes · last: "
                               + StructureVisuals::describe(e->discardPile().lastOperation()))
        + "<span style='color:#9AA39E'>push / pop / peek O(1) at the top · shuffle O(n) · when the draw "
          "pile is empty the discard pile (except its top) is recycled and shuffled"
          + QString(demo ? "" : " · draw pile cards are hidden during a match") + "</span>");

    // ---- Waiting queue ----
    if (demo) {
        queueCanvas_->setStructure(StructureCanvas::Layout::Queue, StructureVisuals::queue(demoQueue_),
                                   "Queue empty");
        queueInfo_->setText(line("Nodes", QString::number(demoQueue_.size()))
                            + line("Last operation", StructureVisuals::describe(demoQueue_.lastOperation()))
                            + "<span style='color:#9AA39E'>enqueue at rear O(1) · dequeue at front O(1) · "
                              "in the demo a guest joins every 6 turns and the front guest enters every 9</span>");
    } else {
        queueCanvas_->setStructure(StructureCanvas::Layout::Queue, {},
                                   "No one is waiting. The queue fills when LAN rooms are full (Phase 5).");
        queueInfo_->setText("Waiting queue for game rooms. Local matches do not use it.");
    }
}
