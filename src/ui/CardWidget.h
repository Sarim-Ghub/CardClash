// CardWidget.h
// One card drawn with QPainter (no image files). Supports face-down cards,
// a smooth hover lift, selection, a coloured glow, a small "pop" when a card
// lands, cards stacked underneath (for the piles) and a dimmed look for cards
// that cannot be played.

#ifndef CARDCLASH_CARDWIDGET_H
#define CARDCLASH_CARDWIDGET_H

#include <QColor>
#include <QWidget>
#include <vector>

#include "../models/Card.h"

class QVariantAnimation;

class CardWidget : public QWidget {
    Q_OBJECT

public:
    enum class Size { Mini, Small, Large };

    explicit CardWidget(const Card& card, Size size = Size::Large, QWidget* parent = nullptr);

    const Card& card() const { return card_; }
    void setCard(const Card& card);
    void setFaceDown(bool faceDown);
    void setInteractive(bool interactive);   // hover + click enabled
    void setPlayable(bool playable);         // false = dimmed
    void setSelected(bool selected);
    bool isSelected() const { return selected_; }

    // Extra looks used on the table
    void setGlow(const QColor& color);       // invalid colour = no glow
    void setStackDepth(int depth);           // face-down cards drawn underneath (draw pile)
    void setCardsBelow(const std::vector<Card>& cards);   // tilted cards underneath (discard pile)
    void pop();                              // short "bounce" when a card lands

    static QSize cardSize(Size size);
    static QSize widgetSize(Size size);      // card + room for lift, glow and stacking
    // Paints a card into any rectangle (also used by the main menu logo).
    static void paintCard(QPainter& p, const QRectF& rect, const Card& card, bool faceDown);

signals:
    void clicked(int cardId);
    void doubleClicked(int cardId);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    Card card_;
    Size size_;
    bool faceDown_;
    bool interactive_;
    bool playable_;
    bool selected_;
    bool hovered_;
    QColor glow_;
    int stackDepth_;
    std::vector<Card> cardsBelow_;

    qreal lift_;                     // 0 = resting, 1 = fully raised
    qreal popScale_;                 // 1 = normal size
    QVariantAnimation* liftAnimation_;
    QVariantAnimation* popAnimation_;

    int liftSpace() const;           // room above the card for the lift
    int margin() const;              // room around the card for glow / tilted cards
    void updateLift();               // animate towards hovered / selected height
};

#endif
