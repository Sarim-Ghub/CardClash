// HowToPlayPage.cpp

#include "HowToPlayPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

HowToPlayPage::HowToPlayPage(QWidget* parent) : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setMaximumWidth(760);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);

    auto* title = new QLabel("How to Play");
    title->setObjectName("title");
    layout->addWidget(title);

    auto* text = new QTextBrowser;
    text->setOpenExternalLinks(false);
    text->setHtml(R"(
<style>
 h3 { color: #8B7CF6; margin-top: 14px; }
 li { margin-bottom: 4px; }
</style>
<h3>Goal</h3>
<p>Be the first player to get rid of all your cards. The winner scores the points left in
everyone else's hand: number cards = face value, Skip / Reverse / Draw Two = 20, wild cards = 50.</p>
<h3>Your turn</h3>
<ul>
 <li>Play one card that matches the <b>active colour</b>, the <b>number</b>, or the <b>symbol</b>
 of the top discard. Wild cards can always be played.</li>
 <li>Or draw one card. If the drawn card can be played you may play it (only that card) or pass.
 If it cannot be played, your turn passes automatically.</li>
 <li>Select a card and press <b>Play</b>, or double-click it. Cards you cannot play are dimmed.</li>
</ul>
<h3>Action cards</h3>
<ul>
 <li><b>Skip</b>: the next player loses their turn.</li>
 <li><b>Reverse</b>: the playing direction changes. With two players it works like Skip.</li>
 <li><b>Draw Two</b>: the next player draws 2 cards and loses their turn.</li>
 <li><b>Wild</b>: choose the new colour.</li>
 <li><b>Wild Draw Four</b>: choose the colour; the next player draws 4 and loses their turn.
 Only allowed when you have <b>no card of the active colour</b>.</li>
 <li>Stacking (+2 on +2, +4 on +4) is off by default and can be turned on in Settings.</li>
</ul>
<h3>CLASH!</h3>
<p>When you are about to have one card left, press <b>CLASH</b>: either on your turn while holding
two cards, or right after playing down to one card. If another player acts before you press it,
you draw <b>2 penalty cards</b>.</p>
<h3>Local multiplayer</h3>
<p>Between turns a handover screen hides the cards. Pass the computer to the named player,
who then presses <i>Show my cards</i>. If a turn timer is set and time runs out, you draw a card
and your turn passes.</p>
)");
    layout->addWidget(text, 1);

    auto* back = new QPushButton("Back");
    auto* row = new QHBoxLayout;
    row->addWidget(back);
    row->addStretch();
    layout->addLayout(row);

    outer->addWidget(panel, 1, Qt::AlignHCenter);
    connect(back, &QPushButton::clicked, this, &HowToPlayPage::backClicked);
}
