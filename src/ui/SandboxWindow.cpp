// SandboxWindow.cpp

#include "SandboxWindow.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

#include "StructureCanvas.h"
#include "StructureVisuals.h"

namespace {

QComboBox* colorCombo()
{
    auto* c = new QComboBox;
    c->addItems({"Red", "Blue", "Green", "Yellow", "Wild (no colour)"});
    return c;
}

QComboBox* typeCombo()
{
    auto* c = new QComboBox;
    c->addItems({"Number", "Skip", "Reverse", "Draw Two", "Wild", "Wild Draw Four"});
    return c;
}

QSpinBox* spin(int min, int max, int value)
{
    auto* s = new QSpinBox;
    s->setRange(min, max);
    s->setValue(value);
    return s;
}

// Adds a button to a grid with two buttons per row.
QPushButton* addButton(QGridLayout* grid, const QString& text, int& index, bool primary = false)
{
    auto* b = new QPushButton(text);
    if (primary) {
        b->setObjectName("primary");
    }
    b->setMinimumHeight(36);
    grid->addWidget(b, index / 2, index % 2);
    index++;
    return b;
}

QString cardsToText(const std::vector<Card>& cards)
{
    QString text;
    for (const Card& c : cards) {
        text += "id " + QString::number(c.id) + ": " + QString::fromStdString(c.toString()) + "\n";
    }
    return text.isEmpty() ? "(no matching records)" : text;
}

QString movesToText(const std::vector<MoveRecord>& moves)
{
    QString text;
    for (const MoveRecord& m : moves) {
        text += "#" + QString::number(m.moveId) + "  " + QString::fromStdString(m.playerName) + "  "
                + QString::fromStdString(m.action) + "  " + QString::fromStdString(m.cardInfo);
        if (!m.note.empty()) {
            text += "   note: " + QString::fromStdString(m.note);
        }
        text += "\n";
    }
    return text.isEmpty() ? "(no matching records)" : text;
}

}

// =====================================================================

SandboxWindow::SandboxWindow(QWidget* parent) : QWidget(parent, Qt::Window), players_(6)
{
    setWindowTitle("Academic Sandbox");
    setAttribute(Qt::WA_DeleteOnClose);
    resize(1180, 760);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(18, 16, 18, 16);
    auto* title = new QLabel("Academic Sandbox");
    title->setObjectName("title");
    auto* subtitle = new QLabel("Add, delete, search, update and display sample records. These are separate "
                                "copies of the structures, so a running match is never affected.");
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(title);
    layout->addWidget(subtitle);

    auto* tabs = new QTabWidget;
    tabs->setStyleSheet(
        "QTabWidget::pane { border: none; }"
        "QTabBar::tab { background: #22262A; color: #9AA39E; padding: 8px 16px; margin-right: 4px;"
        " border-top-left-radius: 8px; border-top-right-radius: 8px; }"
        "QTabBar::tab:selected { background: #34306A; color: #F2EDE4; }");
    tabs->addTab(buildSinglyTab(), "Singly: cards");
    tabs->addTab(buildDoublyTab(), "Doubly: moves");
    tabs->addTab(buildCircularTab(), "Circular: players");
    tabs->addTab(buildStackTab(), "Stack: pile");
    tabs->addTab(buildQueueTab(), "Queue: waiting");
    layout->addWidget(tabs, 1);

    seedSamples();
    refreshAll();
}

QWidget* SandboxWindow::makeTabShell(TabView& view, QWidget* form)
{
    auto* tab = new QWidget;
    auto* row = new QHBoxLayout(tab);

    auto* formScroll = new QScrollArea;
    formScroll->setWidget(form);
    formScroll->setWidgetResizable(true);
    formScroll->setFixedWidth(350);
    row->addWidget(formScroll);

    auto* right = new QVBoxLayout;
    view.info = new QLabel;
    view.info->setObjectName("muted");
    view.info->setWordWrap(true);
    view.status = new QLabel;
    view.status->setWordWrap(true);
    view.status->setMinimumHeight(30);
    view.canvas = new StructureCanvas;
    auto* canvasScroll = new QScrollArea;
    canvasScroll->setWidget(view.canvas);
    canvasScroll->setWidgetResizable(true);
    canvasScroll->setStyleSheet("QScrollArea { background: #1B1E22; border: 1px solid #2C3035; border-radius: 12px; }");
    view.output = new QPlainTextEdit;
    view.output->setReadOnly(true);
    view.output->setMaximumHeight(150);
    view.output->setPlaceholderText("Display and search results appear here");
    view.output->setStyleSheet("font-family: Consolas, 'DejaVu Sans Mono', monospace; font-size: 12px;"
                               "background: #1B1E22; border: 1px solid #2C3035; border-radius: 10px;");
    right->addWidget(view.info);
    right->addWidget(view.status);
    right->addWidget(canvasScroll, 1);
    right->addWidget(view.output);
    row->addLayout(right, 1);
    return tab;
}

void SandboxWindow::report(TabView& view, bool ok, const QString& message, const QString& output)
{
    view.status->setText((ok ? QString::fromUtf8("✔  ") : QString::fromUtf8("✖  ")) + message);
    view.status->setStyleSheet(QString("QLabel { background: %1; color: %2; border-radius: 8px; padding: 6px 10px; }")
                                   .arg(ok ? "#22302A" : "#3A2326", ok ? "#BFF0D8" : "#FFB3B5"));
    if (!output.isNull()) {
        view.output->setPlainText(output);
    }
    refreshAll();
}

Card SandboxWindow::cardFromForm(QSpinBox* id, QComboBox* color, QComboBox* type, QSpinBox* number)
{
    Card card;
    card.id = id->value();
    card.color = static_cast<CardColor>(color->currentIndex());
    card.type = static_cast<CardType>(type->currentIndex());
    card.number = card.type == CardType::Number ? number->value() : -1;
    return card;
}

QString SandboxWindow::cardProblem(const Card& card)
{
    if (card.type == CardType::Number && card.color == CardColor::Wild) {
        return "A number card needs a real colour.";
    }
    if (!card.isWild() && card.color == CardColor::Wild) {
        return "Skip, Reverse and Draw Two need a real colour.";
    }
    return "Invalid card.";
}

void SandboxWindow::seedSamples()
{
    cards_.insertAtEnd(Card(1, CardColor::Red, CardType::Number, 7));
    cards_.insertAtEnd(Card(2, CardColor::Blue, CardType::Skip));
    cards_.insertAtEnd(Card(3, CardColor::Green, CardType::Number, 4));
    cards_.insertAtEnd(Card(4, CardColor::Wild, CardType::Wild));

    const char* names[3] = {"Ali", "Sara", "Hamza"};
    const char* actions[4] = {"PLAY", "DRAW", "PLAY", "CLASH"};
    const char* infos[4] = {"Red 7", "1 card", "Red Skip", ""};
    for (int i = 0; i < 4; i++) {
        MoveRecord r;
        r.moveId = i + 1;
        r.playerId = i % 3 + 1;
        r.playerName = names[i % 3];
        r.action = actions[i];
        r.cardInfo = infos[i];
        moves_.append(r);
    }

    players_.addPlayer(Player(1, "Ali"));
    players_.addPlayer(Player(2, "Sara"));
    players_.addPlayer(Player(3, "Hamza"));

    stack_.push(Card(10, CardColor::Yellow, CardType::Number, 2));
    stack_.push(Card(11, CardColor::Red, CardType::DrawTwo));
    stack_.push(Card(12, CardColor::Blue, CardType::Number, 9));

    queue_.enqueue({1, "Bilal", "ROOM42"});
    queue_.enqueue({2, "Ayesha", "ROOM42"});
}

// =====================================================================
// Singly linked list tab
// =====================================================================

QWidget* SandboxWindow::buildSinglyTab()
{
    auto* form = new QWidget;
    auto* v = new QVBoxLayout(form);
    auto* f = new QFormLayout;
    sllId_ = spin(0, 9999, 20);
    sllColor_ = colorCombo();
    sllType_ = typeCombo();
    sllNumber_ = spin(0, 9, 5);
    sllPosition_ = spin(0, 999, 1);
    f->addRow("Card ID", sllId_);
    f->addRow("Colour", sllColor_);
    f->addRow("Type", sllType_);
    f->addRow("Number", sllNumber_);
    f->addRow("Position", sllPosition_);
    v->addLayout(f);

    auto* grid = new QGridLayout;
    int i = 0;
    QPushButton* addFront = addButton(grid, "Insert at beginning", i, true);
    QPushButton* addEnd = addButton(grid, "Insert at end", i, true);
    QPushButton* addPos = addButton(grid, "Insert at position", i);
    QPushButton* del = addButton(grid, "Delete by ID", i);
    QPushButton* findId = addButton(grid, "Search by ID", i);
    QPushButton* findColor = addButton(grid, "Search by colour", i);
    QPushButton* findType = addButton(grid, "Search by type", i);
    QPushButton* update = addButton(grid, "Update by ID", i);
    QPushButton* display = addButton(grid, "Display", i);
    QPushButton* count = addButton(grid, "Count / is empty", i);
    QPushButton* clear = addButton(grid, "Clear list", i);
    v->addLayout(grid);
    v->addStretch();
    QWidget* tab = makeTabShell(sllView_, form);

    auto insert = [this](int mode) {
        Card card = cardFromForm(sllId_, sllColor_, sllType_, sllNumber_);
        if (!card.isValid()) {
            report(sllView_, false, cardProblem(card));
            return;
        }
        if (cards_.contains(card.id)) {
            report(sllView_, false, "Duplicate: card ID " + QString::number(card.id) + " is already in the list.");
            return;
        }
        bool ok = mode == 0 ? cards_.insertAtBeginning(card)
                : mode == 1 ? cards_.insertAtEnd(card)
                            : cards_.insertAtPosition(card, sllPosition_->value());
        if (!ok) {
            report(sllView_, false, "Position must be between 0 and " + QString::number(cards_.count()) + ".");
            return;
        }
        report(sllView_, true, "Inserted " + QString::fromStdString(card.toString()) + " (new node allocated).");
        sllId_->setValue(sllId_->value() + 1);
    };
    connect(addFront, &QPushButton::clicked, this, [insert]() { insert(0); });
    connect(addEnd, &QPushButton::clicked, this, [insert]() { insert(1); });
    connect(addPos, &QPushButton::clicked, this, [insert]() { insert(2); });

    connect(del, &QPushButton::clicked, this, [this]() {
        if (cards_.isEmpty()) {
            report(sllView_, false, "The list is empty, nothing to delete.");
            return;
        }
        Card removed;
        if (cards_.deleteById(sllId_->value(), removed)) {
            report(sllView_, true, "Deleted node " + QString::fromStdString(removed.toString()) + ".");
        } else {
            report(sllView_, false, "No card with ID " + QString::number(sllId_->value()) + ".");
        }
    });
    connect(findId, &QPushButton::clicked, this, [this]() {
        const Card* c = cards_.searchById(sllId_->value());
        if (c) {
            report(sllView_, true, "Found card ID " + QString::number(c->id) + ".", cardsToText({*c}));
        } else {
            report(sllView_, false, "No card with ID " + QString::number(sllId_->value()) + ".", "");
        }
    });
    connect(findColor, &QPushButton::clicked, this, [this]() {
        std::vector<Card> found = cards_.searchByColor(static_cast<CardColor>(sllColor_->currentIndex()));
        report(sllView_, !found.empty(), QString::number(found.size()) + " card(s) with colour "
                                             + sllColor_->currentText() + ".", cardsToText(found));
    });
    connect(findType, &QPushButton::clicked, this, [this]() {
        std::vector<Card> found = cards_.searchByType(static_cast<CardType>(sllType_->currentIndex()));
        report(sllView_, !found.empty(), QString::number(found.size()) + " card(s) of type "
                                             + sllType_->currentText() + ".", cardsToText(found));
    });
    connect(update, &QPushButton::clicked, this, [this]() {
        Card card = cardFromForm(sllId_, sllColor_, sllType_, sllNumber_);
        if (!cards_.contains(card.id)) {
            report(sllView_, false, "No card with ID " + QString::number(card.id) + " to update.");
        } else if (!card.isValid()) {
            report(sllView_, false, cardProblem(card));
        } else {
            cards_.updateCard(card.id, card);
            report(sllView_, true, "Card ID " + QString::number(card.id) + " is now "
                                       + QString::fromStdString(card.toString()) + ".");
        }
    });
    connect(display, &QPushButton::clicked, this, [this]() {
        report(sllView_, true, "Traversed from head to NULL.",
               QString::fromStdString(cards_.display()) + "\n\n" + cardsToText(cards_.toVector()));
    });
    connect(count, &QPushButton::clicked, this, [this]() {
        report(sllView_, true, QString::number(cards_.count()) + " node(s); empty = "
                                   + (cards_.isEmpty() ? "true" : "false") + ".");
    });
    connect(clear, &QPushButton::clicked, this, [this]() {
        cards_.clear();
        report(sllView_, true, "All nodes deleted. head = tail = nullptr.");
    });
    return tab;
}

void SandboxWindow::refreshSingly()
{
    sllView_.canvas->setStructure(StructureCanvas::Layout::Singly, StructureVisuals::hand(cards_),
                                  "Empty list: head = tail = nullptr");
    sllView_.info->setText("Nodes: " + QString::number(cards_.count()) + "   ·   Last operation: "
                           + StructureVisuals::describe(cards_.lastOperation()));
}

// =====================================================================
// Doubly linked list tab
// =====================================================================

QWidget* SandboxWindow::buildDoublyTab()
{
    auto* form = new QWidget;
    auto* v = new QVBoxLayout(form);
    auto* f = new QFormLayout;
    dllId_ = spin(1, 9999, 5);
    dllPlayer_ = new QLineEdit("Zoya");
    dllAction_ = new QComboBox;
    dllAction_->addItems({"PLAY", "DRAW", "PASS", "CLASH", "PENALTY"});
    dllCard_ = new QLineEdit("Green 4");
    dllNote_ = new QLineEdit;
    dllNote_->setPlaceholderText("Note (the only editable field)");
    f->addRow("Move ID", dllId_);
    f->addRow("Player", dllPlayer_);
    f->addRow("Action", dllAction_);
    f->addRow("Card", dllCard_);
    f->addRow("Note", dllNote_);
    v->addLayout(f);

    auto* grid = new QGridLayout;
    int i = 0;
    QPushButton* append = addButton(grid, "Append (tail)", i, true);
    QPushButton* front = addButton(grid, "Insert at beginning", i, true);
    QPushButton* del = addButton(grid, "Delete by ID", i);
    QPushButton* find = addButton(grid, "Search by ID", i);
    QPushButton* findAction = addButton(grid, "Search by action", i);
    QPushButton* note = addButton(grid, "Update note", i);
    QPushButton* fwd = addButton(grid, "Display forward", i);
    QPushButton* bwd = addButton(grid, "Display backward", i);
    QPushButton* first = addButton(grid, "Replay: first", i);
    QPushButton* prev = addButton(grid, "Replay: previous", i);
    QPushButton* next = addButton(grid, "Replay: next", i);
    QPushButton* clear = addButton(grid, "Clear list", i);
    v->addLayout(grid);
    v->addStretch();
    QWidget* tab = makeTabShell(dllView_, form);

    auto record = [this]() {
        MoveRecord r;
        r.moveId = dllId_->value();
        r.playerName = dllPlayer_->text().trimmed().toStdString();
        r.action = dllAction_->currentText().toStdString();
        r.cardInfo = dllCard_->text().trimmed().toStdString();
        r.note = dllNote_->text().trimmed().toStdString();
        return r;
    };
    auto insert = [this, record](bool atEnd) {
        MoveRecord r = record();
        if (r.playerName.empty()) {
            report(dllView_, false, "Player name cannot be empty.");
            return;
        }
        if (moves_.searchById(r.moveId) != nullptr) {
            report(dllView_, false, "Duplicate: move ID " + QString::number(r.moveId) + " already exists.");
            return;
        }
        bool ok = atEnd ? moves_.append(r) : moves_.insertAtBeginning(r);
        if (!ok) {
            report(dllView_, false, atEnd ? "Append needs a move ID larger than " + QString::number(moves_.nextMoveId() - 1)
                                               + " (history is in time order)."
                                         : "Could not insert at the beginning.");
            return;
        }
        report(dllView_, true, "Inserted move #" + QString::number(r.moveId) + ".");
        dllId_->setValue(moves_.nextMoveId());
    };
    connect(append, &QPushButton::clicked, this, [insert]() { insert(true); });
    connect(front, &QPushButton::clicked, this, [insert]() { insert(false); });
    connect(del, &QPushButton::clicked, this, [this]() {
        if (moves_.isEmpty()) {
            report(dllView_, false, "The list is empty, nothing to delete.");
        } else if (moves_.deleteById(dllId_->value())) {
            report(dllView_, true, "Deleted move #" + QString::number(dllId_->value())
                                       + "; its neighbours now point to each other.");
        } else {
            report(dllView_, false, "No move with ID " + QString::number(dllId_->value()) + ".");
        }
    });
    connect(find, &QPushButton::clicked, this, [this]() {
        const MoveRecord* r = moves_.searchById(dllId_->value());
        if (r) {
            report(dllView_, true, "Found move #" + QString::number(r->moveId) + ".", movesToText({*r}));
        } else {
            report(dllView_, false, "No move with ID " + QString::number(dllId_->value()) + ".", "");
        }
    });
    connect(findAction, &QPushButton::clicked, this, [this]() {
        std::vector<MoveRecord> found = moves_.searchByAction(dllAction_->currentText().toStdString());
        report(dllView_, !found.empty(), QString::number(found.size()) + " move(s) with action "
                                             + dllAction_->currentText() + ".", movesToText(found));
    });
    connect(note, &QPushButton::clicked, this, [this]() {
        if (moves_.updateNote(dllId_->value(), dllNote_->text().trimmed().toStdString())) {
            report(dllView_, true, "Note of move #" + QString::number(dllId_->value()) + " updated.");
        } else {
            report(dllView_, false, "No move with ID " + QString::number(dllId_->value()) + ".");
        }
    });
    connect(fwd, &QPushButton::clicked, this, [this]() {
        report(dllView_, true, "Forward traversal (head -> tail using next).",
               QString::fromStdString(moves_.displayForward()) + "\n\n" + movesToText(moves_.toVectorForward()));
    });
    connect(bwd, &QPushButton::clicked, this, [this]() {
        report(dllView_, true, "Backward traversal (tail -> head using prev).",
               QString::fromStdString(moves_.displayBackward()) + "\n\n" + movesToText(moves_.toVectorBackward()));
    });
    auto replay = [this](int which) {
        bool ok = which == 0 ? moves_.replayFirst() : which == 1 ? moves_.replayPrevious() : moves_.replayNext();
        const MoveRecord* r = moves_.replayCurrent();
        if (r == nullptr) {
            report(dllView_, false, "Nothing to replay.");
        } else {
            report(dllView_, ok, ok ? "Cursor is on move #" + QString::number(r->moveId) + "."
                                    : "Cursor is already at the " + QString(which == 1 ? "start" : "end") + ".",
                   movesToText({*r}));
        }
    };
    connect(first, &QPushButton::clicked, this, [replay]() { replay(0); });
    connect(prev, &QPushButton::clicked, this, [replay]() { replay(1); });
    connect(next, &QPushButton::clicked, this, [replay]() { replay(2); });
    connect(clear, &QPushButton::clicked, this, [this]() {
        moves_.clear();
        dllId_->setValue(1);
        report(dllView_, true, "All nodes deleted.");
    });
    return tab;
}

void SandboxWindow::refreshDoubly()
{
    dllView_.canvas->setStructure(StructureCanvas::Layout::Doubly, StructureVisuals::history(moves_, true),
                                  "Empty list: head = tail = nullptr");
    dllView_.info->setText("Nodes: " + QString::number(moves_.size()) + "   ·   Last operation: "
                           + StructureVisuals::describe(moves_.lastOperation()));
}

// =====================================================================
// Circular linked list tab
// =====================================================================

QWidget* SandboxWindow::buildCircularTab()
{
    auto* form = new QWidget;
    auto* v = new QVBoxLayout(form);
    auto* f = new QFormLayout;
    cllId_ = spin(0, 999, 4);
    cllName_ = new QLineEdit("Zoya");
    cllName_->setMaxLength(16);
    cllScore_ = spin(0, 99999, 0);
    f->addRow("Player ID", cllId_);
    f->addRow("Name", cllName_);
    f->addRow("Score", cllScore_);
    v->addLayout(f);
    auto* hint = new QLabel("This sandbox table holds up to 6 players.");
    hint->setObjectName("muted");
    v->addWidget(hint);

    auto* grid = new QGridLayout;
    int i = 0;
    QPushButton* add = addButton(grid, "Add player", i, true);
    QPushButton* remove = addButton(grid, "Remove player", i);
    QPushButton* find = addButton(grid, "Search player", i);
    QPushButton* update = addButton(grid, "Update player", i);
    QPushButton* next = addButton(grid, "Next turn", i, true);
    QPushButton* skip = addButton(grid, "Skip next", i);
    QPushButton* reverse = addButton(grid, "Reverse direction", i);
    QPushButton* offline = addButton(grid, "Toggle disconnected", i);
    QPushButton* display = addButton(grid, "Display", i);
    QPushButton* clear = addButton(grid, "Clear list", i);
    v->addLayout(grid);
    v->addStretch();
    QWidget* tab = makeTabShell(cllView_, form);

    connect(add, &QPushButton::clicked, this, [this]() {
        QString name = cllName_->text().trimmed();
        if (name.isEmpty()) {
            report(cllView_, false, "Player name cannot be empty.");
        } else if (players_.isFull()) {
            report(cllView_, false, "The table is full.");
        } else if (players_.searchPlayer(cllId_->value()) != nullptr) {
            report(cllView_, false, "Duplicate: player ID " + QString::number(cllId_->value()) + " exists.");
        } else if (!players_.addPlayer(Player(cllId_->value(), name.toStdString()))) {
            report(cllView_, false, "The name " + name + " is already taken.");
        } else {
            report(cllView_, true, name + " added after the tail; tail->next points to head again.");
            cllId_->setValue(cllId_->value() + 1);
        }
    });
    connect(remove, &QPushButton::clicked, this, [this]() {
        if (players_.isEmpty()) {
            report(cllView_, false, "The list is empty, nothing to remove.");
        } else if (players_.removePlayer(cllId_->value())) {
            report(cllView_, true, "Removed player " + QString::number(cllId_->value()) + "; the circle was re-linked.");
        } else {
            report(cllView_, false, "No player with ID " + QString::number(cllId_->value()) + ".");
        }
    });
    connect(find, &QPushButton::clicked, this, [this]() {
        const PlayerNode* n = players_.searchPlayer(cllId_->value());
        if (n) {
            report(cllView_, true, "Found " + QString::fromStdString(n->player.name) + ".",
                   "id " + QString::number(n->player.id) + "  name " + QString::fromStdString(n->player.name)
                       + "  score " + QString::number(n->player.score) + "  status "
                       + QString::fromStdString(statusToString(n->player.status)));
        } else {
            report(cllView_, false, "No player with ID " + QString::number(cllId_->value()) + ".", "");
        }
    });
    connect(update, &QPushButton::clicked, this, [this]() {
        QString name = cllName_->text().trimmed();
        if (players_.searchPlayer(cllId_->value()) == nullptr) {
            report(cllView_, false, "No player with ID " + QString::number(cllId_->value()) + " to update.");
        } else if (!players_.updatePlayer(cllId_->value(), name.toStdString(), cllScore_->value())) {
            report(cllView_, false, name.isEmpty() ? "Name cannot be empty." : "The name " + name + " is already taken.");
        } else {
            report(cllView_, true, "Player " + QString::number(cllId_->value()) + " updated.");
        }
    });
    connect(next, &QPushButton::clicked, this, [this]() {
        PlayerNode* n = players_.moveToNext();
        report(cllView_, n != nullptr, n ? "Turn moved to " + QString::fromStdString(n->player.name) + "."
                                         : "No active player to move to.");
    });
    connect(skip, &QPushButton::clicked, this, [this]() {
        PlayerNode* n = players_.skipNext();
        report(cllView_, n != nullptr, n ? "Skipped one player; turn is now " + QString::fromStdString(n->player.name) + "."
                                         : "No active player to move to.");
    });
    connect(reverse, &QPushButton::clicked, this, [this]() {
        players_.reverseDirection();
        report(cllView_, true, players_.isClockwise() ? "Direction: clockwise (follow next)."
                                                      : "Direction: counter-clockwise (find predecessor).");
    });
    connect(offline, &QPushButton::clicked, this, [this]() {
        const PlayerNode* n = players_.searchPlayer(cllId_->value());
        if (n == nullptr) {
            report(cllView_, false, "No player with ID " + QString::number(cllId_->value()) + ".");
            return;
        }
        bool nowOffline = n->player.status == PlayerStatus::Active;
        players_.setStatus(cllId_->value(), nowOffline ? PlayerStatus::Disconnected : PlayerStatus::Active);
        report(cllView_, true, QString::fromStdString(n->player.name)
                                   + (nowOffline ? " is disconnected and will be skipped." : " reconnected."));
    });
    connect(display, &QPushButton::clicked, this, [this]() {
        report(cllView_, true, "Traversed exactly size() nodes from head.", QString::fromStdString(players_.display()));
    });
    connect(clear, &QPushButton::clicked, this, [this]() {
        players_.clear();
        report(cllView_, true, "Circle broken and all nodes deleted.");
    });
    return tab;
}

void SandboxWindow::refreshCircular()
{
    cllView_.canvas->setStructure(StructureCanvas::Layout::Circular, StructureVisuals::players(players_),
                                  "Empty list", players_.isClockwise());
    cllView_.info->setText("Nodes: " + QString::number(players_.size()) + "   ·   Circle intact: "
                           + (players_.checkIntegrity() ? "yes" : "NO") + "   ·   Last operation: "
                           + StructureVisuals::describe(players_.lastOperation()));
}

// =====================================================================
// Stack tab
// =====================================================================

QWidget* SandboxWindow::buildStackTab()
{
    auto* form = new QWidget;
    auto* v = new QVBoxLayout(form);
    auto* f = new QFormLayout;
    stackId_ = spin(0, 9999, 13);
    stackColor_ = colorCombo();
    stackType_ = typeCombo();
    stackNumber_ = spin(0, 9, 3);
    f->addRow("Card ID", stackId_);
    f->addRow("Colour", stackColor_);
    f->addRow("Type", stackType_);
    f->addRow("Number", stackNumber_);
    v->addLayout(f);

    auto* grid = new QGridLayout;
    int i = 0;
    QPushButton* push = addButton(grid, "Push", i, true);
    QPushButton* pop = addButton(grid, "Pop", i, true);
    QPushButton* peek = addButton(grid, "Peek", i);
    QPushButton* size = addButton(grid, "Size / is empty", i);
    QPushButton* shuffle = addButton(grid, "Shuffle", i);
    QPushButton* display = addButton(grid, "Display", i);
    QPushButton* clear = addButton(grid, "Clear", i);
    v->addLayout(grid);
    v->addStretch();
    QWidget* tab = makeTabShell(stackView_, form);

    connect(push, &QPushButton::clicked, this, [this]() {
        Card card = cardFromForm(stackId_, stackColor_, stackType_, stackNumber_);
        if (!card.isValid()) {
            report(stackView_, false, cardProblem(card));
        } else if (stack_.contains(card.id)) {
            report(stackView_, false, "Duplicate: card ID " + QString::number(card.id) + " is already in the pile.");
        } else {
            stack_.push(card);
            report(stackView_, true, "Pushed " + QString::fromStdString(card.toString()) + " on top.");
            stackId_->setValue(stackId_->value() + 1);
        }
    });
    connect(pop, &QPushButton::clicked, this, [this]() {
        Card c;
        if (stack_.pop(c)) {
            report(stackView_, true, "Popped " + QString::fromStdString(c.toString()) + " from the top.");
        } else {
            report(stackView_, false, "Stack underflow: the pile is empty.");
        }
    });
    connect(peek, &QPushButton::clicked, this, [this]() {
        Card c;
        if (stack_.peek(c)) {
            report(stackView_, true, "Top card is " + QString::fromStdString(c.toString()) + " (not removed).");
        } else {
            report(stackView_, false, "The pile is empty, nothing to peek.");
        }
    });
    connect(size, &QPushButton::clicked, this, [this]() {
        report(stackView_, true, QString::number(stack_.size()) + " card(s); empty = "
                                     + (stack_.isEmpty() ? "true" : "false") + ".");
    });
    connect(shuffle, &QPushButton::clicked, this, [this]() {
        stack_.shuffle(static_cast<unsigned int>(stackId_->value() * 31 + stack_.size()));
        report(stackView_, true, "Shuffled with Fisher-Yates.");
    });
    connect(display, &QPushButton::clicked, this, [this]() {
        report(stackView_, true, "Traversed from top to bottom.", QString::fromStdString(stack_.display()));
    });
    connect(clear, &QPushButton::clicked, this, [this]() {
        stack_.clear();
        report(stackView_, true, "All nodes deleted.");
    });
    return tab;
}

void SandboxWindow::refreshStack()
{
    stackView_.canvas->setStructure(StructureCanvas::Layout::Stack, StructureVisuals::stack(stack_, false),
                                    "Empty stack: top = nullptr");
    stackView_.info->setText("Nodes: " + QString::number(stack_.size()) + "   ·   Last operation: "
                             + StructureVisuals::describe(stack_.lastOperation()));
}

// =====================================================================
// Queue tab
// =====================================================================

QWidget* SandboxWindow::buildQueueTab()
{
    auto* form = new QWidget;
    auto* v = new QVBoxLayout(form);
    auto* f = new QFormLayout;
    queueId_ = spin(0, 999, 3);
    queueName_ = new QLineEdit("Usman");
    queueName_->setMaxLength(16);
    queueRoom_ = new QLineEdit("ROOM42");
    f->addRow("Player ID", queueId_);
    f->addRow("Name", queueName_);
    f->addRow("Room code", queueRoom_);
    v->addLayout(f);

    auto* grid = new QGridLayout;
    int i = 0;
    QPushButton* enqueue = addButton(grid, "Enqueue (rear)", i, true);
    QPushButton* dequeue = addButton(grid, "Dequeue (front)", i, true);
    QPushButton* front = addButton(grid, "Front", i);
    QPushButton* rear = addButton(grid, "Rear", i);
    QPushButton* remove = addButton(grid, "Remove by ID", i);
    QPushButton* size = addButton(grid, "Size / is empty", i);
    QPushButton* display = addButton(grid, "Display", i);
    QPushButton* clear = addButton(grid, "Clear", i);
    v->addLayout(grid);
    v->addStretch();
    QWidget* tab = makeTabShell(queueView_, form);

    auto describeWaiting = [](const WaitingPlayer& w) {
        return QString::fromStdString(w.name) + " (id " + QString::number(w.playerId) + ", room "
               + QString::fromStdString(w.roomCode) + ")";
    };
    connect(enqueue, &QPushButton::clicked, this, [this]() {
        WaitingPlayer w;
        w.playerId = queueId_->value();
        w.name = queueName_->text().trimmed().toStdString();
        w.roomCode = queueRoom_->text().trimmed().toUpper().toStdString();
        if (w.name.empty()) {
            report(queueView_, false, "Name cannot be empty.");
        } else if (w.roomCode.empty()) {
            report(queueView_, false, "Room code cannot be empty.");
        } else if (queue_.contains(w.playerId)) {
            report(queueView_, false, "Duplicate: player " + QString::number(w.playerId) + " is already waiting.");
        } else {
            queue_.enqueue(w);
            report(queueView_, true, QString::fromStdString(w.name) + " joined at the rear.");
            queueId_->setValue(queueId_->value() + 1);
        }
    });
    connect(dequeue, &QPushButton::clicked, this, [this, describeWaiting]() {
        WaitingPlayer w;
        if (queue_.dequeue(w)) {
            report(queueView_, true, describeWaiting(w) + " left the front of the queue.");
        } else {
            report(queueView_, false, "Queue underflow: nobody is waiting.");
        }
    });
    connect(front, &QPushButton::clicked, this, [this, describeWaiting]() {
        WaitingPlayer w;
        report(queueView_, queue_.front(w), queue_.front(w) ? "Front: " + describeWaiting(w) : "Queue is empty.");
    });
    connect(rear, &QPushButton::clicked, this, [this, describeWaiting]() {
        WaitingPlayer w;
        report(queueView_, queue_.rear(w), queue_.rear(w) ? "Rear: " + describeWaiting(w) : "Queue is empty.");
    });
    connect(remove, &QPushButton::clicked, this, [this]() {
        bool ok = queue_.removeById(queueId_->value());
        report(queueView_, ok, ok ? "Player " + QString::number(queueId_->value()) + " left the queue."
                                  : "No waiting player with ID " + QString::number(queueId_->value()) + ".");
    });
    connect(size, &QPushButton::clicked, this, [this]() {
        report(queueView_, true, QString::number(queue_.size()) + " waiting; empty = "
                                     + (queue_.isEmpty() ? "true" : "false") + ".");
    });
    connect(display, &QPushButton::clicked, this, [this]() {
        report(queueView_, true, "Traversed from front to rear.", QString::fromStdString(queue_.display()));
    });
    connect(clear, &QPushButton::clicked, this, [this]() {
        queue_.clear();
        report(queueView_, true, "All nodes deleted.");
    });
    return tab;
}

void SandboxWindow::refreshQueue()
{
    queueView_.canvas->setStructure(StructureCanvas::Layout::Queue, StructureVisuals::queue(queue_),
                                    "Empty queue: front = rear = nullptr");
    queueView_.info->setText("Nodes: " + QString::number(queue_.size()) + "   ·   Last operation: "
                             + StructureVisuals::describe(queue_.lastOperation()));
}

void SandboxWindow::refreshAll()
{
    refreshSingly();
    refreshDoubly();
    refreshCircular();
    refreshStack();
    refreshQueue();
}
