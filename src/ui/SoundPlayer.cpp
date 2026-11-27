// SoundPlayer.cpp

#include "SoundPlayer.h"

#include "../controllers/GameController.h"

#ifdef CARDCLASH_HAS_SOUND
#include <QSoundEffect>
#include <QUrl>
#endif

SoundPlayer::SoundPlayer(GameController* controller, QObject* parent)
    : QObject(parent), controller_(controller), lastHistorySize_(0), lastMoveId_(0), wasMyTurn_(false)
{
#ifdef CARDCLASH_HAS_SOUND
    const QStringList names = {"card_play", "card_draw", "clash", "win", "your_turn"};
    for (const QString& name : names) {
        auto* effect = new QSoundEffect(this);
        effect->setSource(QUrl("qrc:/sounds/" + name + ".wav"));
        effects_.insert(name, effect);
    }
#endif
    connect(controller_, &GameController::stateChanged, this, &SoundPlayer::onStateChanged);
}

bool SoundPlayer::isAvailable()
{
#ifdef CARDCLASH_HAS_SOUND
    return true;
#else
    return false;
#endif
}

void SoundPlayer::play(const QString& name)
{
#ifdef CARDCLASH_HAS_SOUND
    const AppSettings& s = controller_->settings();
    QSoundEffect* effect = effects_.value(name, nullptr);
    if (effect == nullptr || !s.soundEnabled || s.volume <= 0) {
        return;
    }
    effect->setVolume(s.volume / 100.0);
    effect->play();
#else
    Q_UNUSED(name);
#endif
}

void SoundPlayer::onStateChanged()
{
    if (!controller_->hasMatch()) {
        return;
    }
    const DoublyLinkedList& history = controller_->engine().history();
    // A new match (or rematch) starts a new history: forget the old position.
    if (history.size() < lastHistorySize_ || history.tail() == nullptr
        || history.tail()->record.moveId < lastMoveId_) {
        lastMoveId_ = 0;
    }

    // Walk back from the tail over the moves we have not heard yet and keep
    // the most important one.
    int best = 0;                       // 0 none, 1 draw, 2 play, 3 clash, 4 win
    for (const HistoryNode* n = history.tail(); n != nullptr && n->record.moveId > lastMoveId_; n = n->prev) {
        const std::string& a = n->record.action;
        int rank = a == "WIN" ? 4 : a == "CLASH" ? 3 : a == "PLAY" ? 2 : (a == "DRAW" || a == "PENALTY") ? 1 : 0;
        best = std::max(best, rank);
    }
    bool firstLook = lastMoveId_ == 0;
    lastHistorySize_ = history.size();
    lastMoveId_ = history.tail() ? history.tail()->record.moveId : 0;

    bool myTurn = controller_->isViewersTurn();
    if (!firstLook) {
        static const char* names[] = {"", "card_draw", "card_play", "clash", "win"};
        if (best > 0) {
            play(names[best]);
        } else if (myTurn && !wasMyTurn_) {
            play("your_turn");
        }
    }
    wasMyTurn_ = myTurn;
}
