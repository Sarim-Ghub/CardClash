// SoundPlayer.h
// Short sound effects for the game (Phase 7). It listens to the controller:
// after every change it looks at the NEW moves in the history (our doubly
// linked list, walked from the tail backwards) and plays one sound:
//   WIN -> win, CLASH -> clash, PLAY -> card, DRAW -> draw,
//   and a soft ping when it becomes your turn.
// The sounds are small WAV files built into the program (resources/sounds).
// If Qt Multimedia is missing at build time, the game is simply silent.

#ifndef CARDCLASH_SOUNDPLAYER_H
#define CARDCLASH_SOUNDPLAYER_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class GameController;
class QSoundEffect;

class SoundPlayer : public QObject {
    Q_OBJECT

public:
    explicit SoundPlayer(GameController* controller, QObject* parent = nullptr);

    static bool isAvailable();         // false when built without Qt Multimedia
    void play(const QString& name);    // "card_play", "card_draw", "clash", "win", "your_turn"

private:
    GameController* controller_;
    QHash<QString, QSoundEffect*> effects_;
    int lastHistorySize_;
    int lastMoveId_;
    bool wasMyTurn_;

    void onStateChanged();
};

#endif
