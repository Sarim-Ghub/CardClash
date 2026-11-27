// ResultsPage.cpp

#include "ResultsPage.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {
// A small "stat tile": big number with a caption.
QLabel* makeStat(QGridLayout* grid, int column, const QString& caption)
{
    auto* box = new QFrame;
    box->setObjectName("panel");
    auto* layout = new QVBoxLayout(box);
    auto* value = new QLabel("0");
    value->setStyleSheet("font-size: 24px; font-weight: 700;");
    auto* label = new QLabel(caption);
    label->setObjectName("muted");
    layout->addWidget(value);
    layout->addWidget(label);
    grid->addWidget(box, 0, column);
    return value;
}
}

ResultsPage::ResultsPage(QWidget* parent) : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(680);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(30, 26, 30, 26);
    layout->setSpacing(14);

    winner_ = new QLabel;
    winner_->setObjectName("title");
    winner_->setAlignment(Qt::AlignCenter);
    subtitle_ = new QLabel;
    subtitle_->setObjectName("subtitle");
    subtitle_->setAlignment(Qt::AlignCenter);
    layout->addWidget(winner_);
    layout->addWidget(subtitle_);

    scoreboard_ = new QTableWidget(0, 4);
    scoreboard_->setHorizontalHeaderLabels({"Player", "Cards left", "Points in hand", "Total score"});
    scoreboard_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    scoreboard_->verticalHeader()->hide();
    scoreboard_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    scoreboard_->setSelectionMode(QAbstractItemView::NoSelection);
    scoreboard_->setFocusPolicy(Qt::NoFocus);       // no focus box around a cell
    scoreboard_->setMinimumHeight(190);
    layout->addWidget(scoreboard_);

    auto* stats = new QGridLayout;
    turns_ = makeStat(stats, 0, "Total turns");
    played_ = makeStat(stats, 1, "Cards played");
    drawn_ = makeStat(stats, 2, "Cards drawn");
    duration_ = makeStat(stats, 3, "Duration");
    layout->addLayout(stats);

    auto* buttons = new QHBoxLayout;
    auto* menu = new QPushButton("Main Menu");
    auto* rematch = new QPushButton("Rematch");
    rematch->setObjectName("primary");
    auto* replay = new QPushButton("Watch Replay");
    buttons->addWidget(menu);
    buttons->addWidget(replay);
    buttons->addStretch();
    buttons->addWidget(rematch);
    layout->addLayout(buttons);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(rematch, &QPushButton::clicked, this, &ResultsPage::rematchClicked);
    connect(menu, &QPushButton::clicked, this, &ResultsPage::menuClicked);
    connect(replay, &QPushButton::clicked, this, &ResultsPage::replayClicked);
}

void ResultsPage::showResults(const GameController& controller)
{
    const GameEngine& e = controller.engine();
    int winnerId = e.winnerId();
    if (winnerId >= 0) {
        winner_->setText(controller.playerName(winnerId) + " wins!");
    } else {
        winner_->setText("Match ended");
    }

    std::vector<Player> players = e.players().toVector();
    subtitle_->setText(QString::number(players.size()) + " players  ·  points carry over to the rematch");

    scoreboard_->setRowCount(static_cast<int>(players.size()));
    for (int row = 0; row < static_cast<int>(players.size()); row++) {
        const Player& p = players[row];
        int handPoints = 0;
        const SinglyLinkedList* hand = e.handOf(p.id);
        for (const CardNode* n = hand ? hand->head() : nullptr; n != nullptr; n = n->next) {
            handPoints += n->card.points();
        }
        QString name = QString::fromStdString(p.name);
        if (p.id == winnerId) {
            name = QString::fromUtf8("★ ") + name;
        }
        if (controller.isComputer(p.id)) {
            name += "  (CPU)";
        }
        auto* nameItem = new QTableWidgetItem(name);
        auto* cardsItem = new QTableWidgetItem(QString::number(e.handCount(p.id)));
        auto* pointsItem = new QTableWidgetItem(QString::number(handPoints));
        auto* scoreItem = new QTableWidgetItem(QString::number(p.score));
        for (QTableWidgetItem* item : {cardsItem, pointsItem, scoreItem}) {
            item->setTextAlignment(Qt::AlignCenter);
        }
        scoreboard_->setItem(row, 0, nameItem);
        scoreboard_->setItem(row, 1, cardsItem);
        scoreboard_->setItem(row, 2, pointsItem);
        scoreboard_->setItem(row, 3, scoreItem);
    }

    const MatchStats& s = e.stats();
    turns_->setText(QString::number(s.totalTurns));
    played_->setText(QString::number(s.cardsPlayed));
    drawn_->setText(QString::number(s.cardsDrawn));
    long long seconds = s.durationSeconds();
    duration_->setText(QString("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0')));
}
