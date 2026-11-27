// GameTablePage.h
// The gameplay arena: opponents around an emerald table, draw and discard
// piles in the middle, the viewer's hand along the bottom, action buttons,
// turn information, a history panel and a pause menu.
//
// The page only READS the game state through GameController::engine()
// and sends actions to the controller. It never changes engine data.

#ifndef CARDCLASH_GAMETABLEPAGE_H
#define CARDCLASH_GAMETABLEPAGE_H

#include <QFrame>
#include <QHash>
#include <QPoint>
#include <QWidget>
#include <functional>
#include <vector>

#include "../controllers/GameController.h"

class CardWidget;
class QHBoxLayout;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;
class QVariantAnimation;

// Small panel for one opponent: avatar, name, card count, mini card fan.
class OpponentWidget : public QFrame {
    Q_OBJECT

public:
    explicit OpponentWidget(QWidget* parent = nullptr);
    void setInfo(const QString& name, int cardCount, bool isCurrent, bool isOffline,
                 bool isComputer, bool clashPending, int score);
    void setPulse(qreal pulse);              // 0..1, makes the "current player" glow breathe

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString name_;
    int cardCount_;
    bool isCurrent_;
    bool isOffline_;
    bool isComputer_;
    bool clashPending_;
    int score_;
    qreal pulse_;
};

// The green table surface (painted background).
class TableSurface : public QFrame {
public:
    explicit TableSurface(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

// The discard pile in the middle of the table. Like on a real table, every
// card lies a little crooked on top of the cards played before it, so the
// last few moves stay visible underneath the top card.
class DiscardPile : public QWidget {
public:
    explicit DiscardPile(QWidget* parent = nullptr);
    void setCards(const std::vector<Card>& topFirst);   // top card first
    void setGlow(const QColor& color);                  // active colour around the top card
    void pop();                                         // small bounce when a card lands
    qreal topAngle() const;                             // tilt of the top card in degrees
    QPoint topCenter() const;                           // centre of the top card (widget coordinates)

    // A "random" number from -1 to 1 that is always the same for the same
    // card, so the pile does not jump around every time the screen is redrawn.
    static qreal jitter(int cardId, int salt);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<Card> cards_;
    QColor glow_;
    qreal popScale_;
    QVariantAnimation* popAnimation_;
    qreal angleOf(int index) const;
    QPointF offsetOf(int index) const;
};

// A see-through layer over the page that draws a big arrow from the middle of
// the table to the player whose turn it is.
class TurnArrow : public QWidget {
public:
    explicit TurnArrow(QWidget* parent = nullptr);
    // 'from' = rectangle the arrow starts outside of (the piles),
    // 'to'   = rectangle it points at (a player's panel). Empty 'to' hides it.
    void setTarget(const QRectF& from, const QRectF& to);
    void setPulse(qreal pulse);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QRectF from_;
    QRectF to_;
    qreal pulse_;
};

// The viewer's hand. Cards are placed by hand (not by a layout) so they can
// overlap like a real fan when there are many of them.
class HandArea : public QWidget {
public:
    explicit HandArea(QWidget* parent = nullptr);
    void setCards(const QList<CardWidget*>& cards);    // old cards are deleted
    const QList<CardWidget*>& cards() const { return cards_; }

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QList<CardWidget*> cards_;
    void placeCards();

protected:
    void paintEvent(QPaintEvent* event) override;     // glass tray behind the cards
};

class GameTablePage : public QWidget {
    Q_OBJECT

public:
    explicit GameTablePage(GameController* controller, QWidget* parent = nullptr);

public slots:
    void refresh();
    void showNotification(const QString& text, bool ok);
    void updateTimer(int secondsLeft);
    void hidePauseMenu();

signals:
    void restartRequested();
    void quitToMenuRequested();
    void inspectorRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    GameController* controller_;
    int selectedCardId_;

    // Top bar
    QLabel* turnLabel_;
    QLabel* directionLabel_;
    QLabel* colorDot_;
    QLabel* colorLabel_;
    QLabel* timerLabel_;
    QPushButton* historyButton_;
    QPushButton* inspectorButton_;
    QPushButton* pauseButton_;

    // Table
    OpponentWidget* opponentLeft_;
    OpponentWidget* opponentTop_;
    OpponentWidget* opponentRight_;
    CardWidget* drawPileCard_;
    DiscardPile* discardCard_;
    QLabel* drawCountLabel_;
    QLabel* statusLabel_;

    TableSurface* table_;
    QWidget* piles_;                  // draw + discard pile area (arrow starts here)
    TurnArrow* turnArrow_;

    // Turn bar (just above the hand): what to do now + the action buttons
    QFrame* turnBar_;
    QLabel* turnHint_;

    // Hand + actions
    QLabel* handTitle_;
    HandArea* handContainer_;
    QPushButton* playButton_;
    QPushButton* drawButton_;
    QPushButton* passButton_;
    QPushButton* clashButton_;
    QLabel* toast_;
    QTimer* toastTimer_;

    // Side panel + pause overlay
    QListWidget* historyList_;
    QWidget* historyPanel_;
    QWidget* pauseOverlay_;

    void buildHand();
    void updateOpponents();
    void updateHistory();
    void onCardClicked(int cardId);
    void onCardDoubleClicked(int cardId);
    void playSelected();
    void showPauseMenu();
    void updateTurnBar();
    // History slides in from the right only when the player asks for it.
    bool historyOpen_;
    void setHistoryOpen(bool open);
    void placeHistoryPanel(bool open);
    void updateTurnArrow();
    void placeToast();

    // Breathing glow for the current player and the arrow
    QTimer* pulseTimer_;
    qreal pulsePhase_;
    void onPulse();

    // ---- Animations ----
    int lastTopCardId_;               // to notice a newly played card
    int lastDiscardSize_;
    long long lastMatchStart_;        // detects a new match / rematch
    QHash<int, int> lastHandCounts_;  // player id -> cards, to notice draws
    QPoint playedFrom_;               // where the viewer's played card started
    bool hasPlayedFrom_;
    int animationsRunning_;
    void animateChanges();
    void animateCard(const Card& card, bool faceDown, QPoint from, QPoint to,
                     std::function<void()> onFinished, qreal endAngle = 0);
    QPoint centerOf(QWidget* widget) const;
    QWidget* opponentWidgetFor(int playerId);
    int animationMs() const;
};

#endif
