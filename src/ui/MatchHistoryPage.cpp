// MatchHistoryPage.cpp

#include "MatchHistoryPage.h"

#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "ReplayDialog.h"

MatchHistoryPage::MatchHistoryPage(QWidget* parent) : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);

    auto* title = new QLabel("Match History");
    title->setObjectName("title");
    auto* subtitle = new QLabel("Every finished or abandoned match is saved as a JSON file. Select one to see "
                                "its details or watch the replay.");
    subtitle->setObjectName("subtitle");
    outer->addWidget(title);
    outer->addWidget(subtitle);

    auto* row = new QHBoxLayout;
    list_ = new QListWidget;
    list_->setMinimumWidth(380);
    row->addWidget(list_, 2);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(20, 18, 20, 18);
    details_ = new QLabel("No match selected.");
    details_->setTextFormat(Qt::RichText);
    details_->setWordWrap(true);
    details_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    panelLayout->addWidget(details_, 1);
    auto* buttons = new QHBoxLayout;
    deleteButton_ = new QPushButton("Delete");
    deleteButton_->setObjectName("danger");
    replayButton_ = new QPushButton("Watch Replay");
    replayButton_->setObjectName("primary");
    buttons->addWidget(deleteButton_);
    buttons->addStretch();
    buttons->addWidget(replayButton_);
    panelLayout->addLayout(buttons);
    row->addWidget(panel, 3);
    outer->addLayout(row, 1);

    auto* back = new QPushButton("Back");
    auto* bottom = new QHBoxLayout;
    bottom->addWidget(back);
    bottom->addStretch();
    outer->addLayout(bottom);

    connect(back, &QPushButton::clicked, this, &MatchHistoryPage::backClicked);
    connect(list_, &QListWidget::currentRowChanged, this, &MatchHistoryPage::showDetails);
    connect(replayButton_, &QPushButton::clicked, this, [this]() {
        int row = list_->currentRow();
        if (row < 0 || row >= matches_.size()) {
            return;
        }
        const SavedMatch& m = matches_[row];
        ReplayDialog dialog(m.moves, m.savedAt, this);
        dialog.exec();
    });
    connect(deleteButton_, &QPushButton::clicked, this, [this]() {
        int row = list_->currentRow();
        if (row < 0 || row >= matches_.size()) {
            return;
        }
        if (QMessageBox::question(this, "Delete match", "Delete this saved match?") == QMessageBox::Yes) {
            MatchHistoryStore::remove(matches_[row].fileName);
            reload();
        }
    });
}

void MatchHistoryPage::reload()
{
    matches_ = MatchHistoryStore::loadAll();
    list_->clear();
    for (const SavedMatch& m : matches_) {
        QDateTime when = QDateTime::fromString(m.savedAt, Qt::ISODate);
        QString names;
        for (const SavedPlayer& p : m.players) {
            names += (names.isEmpty() ? "" : ", ") + p.name;
        }
        QString text = when.toString("dd MMM yyyy  hh:mm") + "\n"
                       + (m.result == "Finished" ? m.winnerName + " won" : QString("Abandoned"))
                       + "  ·  " + names;
        list_->addItem(text);
    }
    if (matches_.isEmpty()) {
        details_->setText("No saved matches yet. Finish a match and it will appear here.");
    } else {
        list_->setCurrentRow(0);
    }
    replayButton_->setEnabled(!matches_.isEmpty());
    deleteButton_->setEnabled(!matches_.isEmpty());
}

void MatchHistoryPage::showDetails()
{
    int row = list_->currentRow();
    if (row < 0 || row >= matches_.size()) {
        return;
    }
    const SavedMatch& m = matches_[row];
    QString html = "<h2>" + (m.result == "Finished" ? m.winnerName.toHtmlEscaped() + " won" : QString("Abandoned match"))
                   + "</h2><table cellspacing='6'><tr><th align='left'>Player</th><th>Cards left</th><th>Score</th></tr>";
    for (const SavedPlayer& p : m.players) {
        html += "<tr><td>" + p.name.toHtmlEscaped() + (p.isComputer ? " (CPU)" : "") + "</td><td align='center'>"
                + QString::number(p.cardsLeft) + "</td><td align='center'>" + QString::number(p.score) + "</td></tr>";
    }
    html += "</table><p><b>Turns:</b> " + QString::number(m.totalTurns) + " &nbsp; <b>Cards played:</b> "
            + QString::number(m.cardsPlayed) + " &nbsp; <b>Cards drawn:</b> " + QString::number(m.cardsDrawn)
            + "<br><b>Duration:</b> " + QString::number(m.durationSeconds / 60) + " min "
            + QString::number(m.durationSeconds % 60) + " s &nbsp; <b>Recorded moves:</b> "
            + QString::number(m.moves.size()) + "</p>";
    details_->setText(html);
}
