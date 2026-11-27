// CardWidget.cpp
//
// Every card is painted in code with QPainter, so the project needs no image
// files for cards. A card face has:
//   - a cream outer border,
//   - an inner panel with a colour gradient, a faint diagonal pattern and a
//     soft light reflection in the top-left corner,
//   - a tilted oval in the middle,
//   - a big symbol with a dark outline and a drop shadow,
//   - small symbols in two corners.
// The back shows a purple pattern with a red oval and the CARD CLASH logo.

#include "CardWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QtMath>

#include "Theme.h"

namespace {

// Text turned into a shape, centred on 'center'. A shape can be outlined,
// which plain drawText cannot do.
QPainterPath textPath(const QString& text, qreal pixelHeight, QPointF center)
{
    QFont font;
    font.setPixelSize(qMax(4, qRound(pixelHeight)));
    font.setWeight(QFont::Black);
    QPainterPath path;
    path.addText(0, 0, font, text);
    QRectF box = path.boundingRect();
    path.translate(center - box.center());
    return path;
}

// One arrow pointing right, centred on (0, 0).
QPainterPath arrowPath(qreal length, qreal thickness, qreal head)
{
    QPainterPath path;
    QPolygonF shape;
    shape << QPointF(-length / 2, -thickness / 2)
          << QPointF(length / 2 - head, -thickness / 2)
          << QPointF(length / 2 - head, -head * 0.75)
          << QPointF(length / 2, 0)
          << QPointF(length / 2 - head, head * 0.75)
          << QPointF(length / 2 - head, thickness / 2)
          << QPointF(-length / 2, thickness / 2);
    path.addPolygon(shape);
    path.closeSubpath();
    return path;
}

// The symbol of a card as a shape: number, +2, +4, W, skip sign or reverse arrows.
// 'size' is roughly the height of the symbol.
QPainterPath symbolPath(const Card& card, QPointF center, qreal size, bool compact)
{
    switch (card.type) {
    case CardType::Number:
        return textPath(QString::number(card.number), size, center);
    case CardType::DrawTwo:
        return textPath("+2", size * 0.85, center);
    case CardType::WildDrawFour:
        return textPath("+4", size * 0.85, center);
    case CardType::Wild:
        return compact ? textPath("W", size * 0.85, center) : QPainterPath();
    case CardType::Skip: {
        // A ring with a slash through it
        qreal d = size * 0.95;
        QPainterPath ring;
        ring.addEllipse(QPointF(0, 0), d / 2, d / 2);
        QPainterPath hole;
        hole.addEllipse(QPointF(0, 0), d * 0.32, d * 0.32);
        ring = ring.subtracted(hole);
        QPainterPath slash;
        slash.addRect(QRectF(-d * 0.4, -d * 0.09, d * 0.8, d * 0.18));
        slash = QTransform().rotate(-45).map(slash);
        QPainterPath result = ring.united(slash);
        result.translate(center);
        return result;
    }
    case CardType::Reverse: {
        // Two arrows pointing in opposite directions
        qreal length = size * 0.95;
        QPainterPath first = arrowPath(length, size * 0.17, size * 0.3);
        first.translate(size * 0.06, -size * 0.17);
        QPainterPath second = QTransform().rotate(180).map(arrowPath(length, size * 0.17, size * 0.3));
        second.translate(-size * 0.06, size * 0.17);
        QPainterPath result = QTransform().rotate(-40).map(first.united(second));
        result.translate(center);
        return result;
    }
    }
    return QPainterPath();
}

// Fill a shape with a dark outline and a small drop shadow behind it.
void drawOutlined(QPainter& p, const QPainterPath& path, const QColor& fill,
                  const QColor& outline, qreal outlineWidth)
{
    if (path.isEmpty()) {
        return;
    }
    p.save();
    p.setBrush(Qt::NoBrush);
    // Shadow
    p.setPen(QPen(QColor(0, 0, 0, 90), outlineWidth * 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path.translated(0, outlineWidth * 1.1));
    // Outline
    p.setPen(QPen(outline, outlineWidth * 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    // Fill
    p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawPath(path);
    p.restore();
}

}  // namespace

// =====================================================================
// Widget
// =====================================================================

CardWidget::CardWidget(const Card& card, Size size, QWidget* parent)
    : QWidget(parent), card_(card), size_(size), faceDown_(false),
      interactive_(false), playable_(true), selected_(false), hovered_(false),
      stackDepth_(0), lift_(0), popScale_(1.0)
{
    setFixedSize(widgetSize(size_));
    setAttribute(Qt::WA_TranslucentBackground);

    liftAnimation_ = new QVariantAnimation(this);
    liftAnimation_->setDuration(130);
    liftAnimation_->setEasingCurve(QEasingCurve::OutCubic);
    connect(liftAnimation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        lift_ = v.toReal();
        update();
    });

    popAnimation_ = new QVariantAnimation(this);
    popAnimation_->setDuration(280);
    popAnimation_->setStartValue(1.0);
    popAnimation_->setKeyValueAt(0.4, 1.12);
    popAnimation_->setEndValue(1.0);
    connect(popAnimation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        popScale_ = v.toReal();
        update();
    });
}

QSize CardWidget::cardSize(Size size)
{
    switch (size) {
    case Size::Mini:  return QSize(26, 38);
    case Size::Small: return QSize(62, 92);
    case Size::Large: return QSize(92, 136);
    }
    return QSize(92, 136);
}

QSize CardWidget::widgetSize(Size size)
{
    int lift = size == Size::Large ? 18 : 0;
    int margin = size == Size::Large ? 8 : (size == Size::Small ? 4 : 0);
    QSize card = cardSize(size);
    return QSize(card.width() + 2 * margin, card.height() + lift + 2 * margin);
}

int CardWidget::liftSpace() const
{
    return size_ == Size::Large ? 18 : 0;
}

int CardWidget::margin() const
{
    return size_ == Size::Large ? 8 : (size_ == Size::Small ? 4 : 0);
}

void CardWidget::setCard(const Card& card) { card_ = card; update(); }
void CardWidget::setFaceDown(bool faceDown) { faceDown_ = faceDown; update(); }
void CardWidget::setPlayable(bool playable) { playable_ = playable; updateLift(); update(); }
void CardWidget::setGlow(const QColor& color) { glow_ = color; update(); }
void CardWidget::setStackDepth(int depth) { stackDepth_ = qBound(0, depth, 3); update(); }

void CardWidget::setCardsBelow(const std::vector<Card>& cards)
{
    cardsBelow_ = cards;
    update();
}

void CardWidget::setSelected(bool selected)
{
    selected_ = selected;
    // A new hand is built after every move, so a selected card starts raised.
    lift_ = selected ? 1.0 : lift_;
    updateLift();
    update();
}

void CardWidget::setInteractive(bool interactive)
{
    interactive_ = interactive;
    setCursor(interactive ? Qt::PointingHandCursor : Qt::ArrowCursor);
    updateLift();
    update();
}

void CardWidget::pop()
{
    popAnimation_->stop();
    popAnimation_->start();
}

void CardWidget::updateLift()
{
    qreal target = 0;
    if (interactive_ && liftSpace() > 0) {
        if (selected_) {
            target = 1.0;
        } else if (hovered_ && playable_) {
            target = 0.5;
        }
    }
    if (qFuzzyCompare(target + 1, lift_ + 1)) {
        return;
    }
    liftAnimation_->stop();
    liftAnimation_->setStartValue(lift_);
    liftAnimation_->setEndValue(target);
    liftAnimation_->start();
}

void CardWidget::enterEvent(QEnterEvent*)
{
    hovered_ = true;
    updateLift();
}

void CardWidget::leaveEvent(QEvent*)
{
    hovered_ = false;
    updateLift();
}

void CardWidget::mousePressEvent(QMouseEvent* event)
{
    if (interactive_ && event->button() == Qt::LeftButton) {
        emit clicked(card_.id);
    }
}

void CardWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (interactive_ && event->button() == Qt::LeftButton) {
        emit doubleClicked(card_.id);
    }
}

void CardWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QSize s = cardSize(size_);
    qreal liftPixels = lift_ * liftSpace();
    QRectF rect(margin(), margin() + liftSpace() - liftPixels, s.width(), s.height());
    qreal radius = rect.width() * 0.12;

    // Cards underneath: a slightly messy discard pile ...
    qreal angles[3] = {-8, 6, -3};
    for (int i = static_cast<int>(cardsBelow_.size()) - 1; i >= 0 && i < 3; i--) {
        p.save();
        p.translate(rect.center());
        p.rotate(angles[i]);
        p.translate(-rect.center());
        paintCard(p, rect, cardsBelow_[i], false);
        p.restore();
    }
    // ... or a neat stack of face-down cards (the draw pile).
    for (int i = stackDepth_; i >= 1; i--) {
        paintCard(p, rect.translated(i * 1.5, i * 2.0), Card(), true);
    }

    // Soft shadow, bigger when the card is raised
    p.setPen(Qt::NoPen);
    for (int k = 0; k < 4; k++) {
        p.setBrush(QColor(0, 0, 0, 34 - k * 7));
        qreal grow = k * 1.6;
        p.drawRoundedRect(rect.adjusted(-grow, -grow, grow, grow).translated(0, 3 + lift_ * 5),
                          radius + grow, radius + grow);
    }

    // Coloured glow (playable card, active colour on the discard pile, ...)
    if (glow_.isValid()) {
        for (int k = 4; k >= 1; k--) {
            QColor c = glow_;
            c.setAlpha(150 / k);
            p.setPen(QPen(c, 2.2));
            p.setBrush(Qt::NoBrush);
            qreal grow = k * 1.7;
            p.drawRoundedRect(rect.adjusted(-grow, -grow, grow, grow), radius + grow, radius + grow);
        }
    }

    // "Pop" when a card lands: scale around the card centre
    if (!qFuzzyCompare(popScale_, 1.0)) {
        p.translate(rect.center());
        p.scale(popScale_, popScale_);
        p.translate(-rect.center());
    }

    paintCard(p, rect, card_, faceDown_);

    if (selected_) {
        p.setBrush(Qt::NoBrush);
        QColor halo = Theme::Accent;
        halo.setAlpha(90);
        p.setPen(QPen(halo, 7));
        p.drawRoundedRect(rect.adjusted(-2, -2, 2, 2), radius + 2, radius + 2);
        p.setPen(QPen(Theme::Accent, 3));
        p.drawRoundedRect(rect.adjusted(-1, -1, 1, 1), radius + 1, radius + 1);
    }
    if (!playable_ && !faceDown_) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(18, 20, 24, 155));          // dim unplayable cards
        p.drawRoundedRect(rect, radius, radius);
    }
}

// =====================================================================
// Painting one card (static, shared with other screens)
// =====================================================================

void CardWidget::paintCard(QPainter& p, const QRectF& rect, const Card& card, bool faceDown)
{
    qreal w = rect.width();
    qreal radius = w * 0.12;
    bool tiny = w <= 40;
    qreal border = w * (tiny ? 0.08 : 0.06);
    QRectF inner = rect.adjusted(border, border, -border, -border);
    qreal innerRadius = radius * 0.7;
    QPainterPath innerShape;
    innerShape.addRoundedRect(inner, innerRadius, innerRadius);

    p.save();
    p.setRenderHint(QPainter::Antialiasing);

    // ---- Back of the card ----
    if (faceDown) {
        p.setPen(QPen(QColor(0, 0, 0, 120), qMax<qreal>(1.0, w * 0.012)));
        p.setBrush(QColor("#0F1015"));
        p.drawRoundedRect(rect, radius, radius);

        QLinearGradient back(inner.topLeft(), inner.bottomRight());
        back.setColorAt(0, QColor("#4A38A8"));
        back.setColorAt(1, QColor("#1C1647"));
        p.setPen(Qt::NoPen);
        p.setBrush(back);
        p.drawPath(innerShape);

        // Diamond pattern
        p.setClipPath(innerShape);
        if (!tiny) {
            p.setPen(QPen(QColor(255, 255, 255, 22), 1));
            qreal step = w * 0.11;
            for (qreal x = inner.left() - inner.height(); x < inner.right(); x += step) {
                p.drawLine(QPointF(x, inner.top()), QPointF(x + inner.height(), inner.bottom()));
                p.drawLine(QPointF(x, inner.bottom()), QPointF(x + inner.height(), inner.top()));
            }
        }
        // Red oval with the logo
        p.save();
        p.translate(inner.center());
        p.rotate(-24);
        QRectF oval(-inner.width() * 0.42, -inner.height() * 0.3, inner.width() * 0.84, inner.height() * 0.6);
        QRadialGradient red(QPointF(-oval.width() * 0.15, -oval.height() * 0.2), oval.width() * 0.7);
        red.setColorAt(0, QColor("#FF6B6F"));
        red.setColorAt(1, QColor("#B3262B"));
        p.setBrush(red);
        p.setPen(QPen(QColor(255, 255, 255, 210), qMax<qreal>(1.0, w * 0.025)));
        p.drawEllipse(oval);
        if (w > 40) {
            QColor gold("#F5C451");
            QColor dark("#2A0E10");
            drawOutlined(p, textPath("CARD", w * 0.17, QPointF(0, -w * 0.1)), gold, dark, w * 0.018);
            drawOutlined(p, textPath("CLASH", w * 0.17, QPointF(0, w * 0.1)), Qt::white, dark, w * 0.018);
        }
        p.restore();
        p.restore();
        return;
    }

    // ---- Front of the card ----
    bool isWild = card.isWild();
    QColor base = Theme::cardColor(isWild ? CardColor::Wild : card.color);

    // Cream outer border
    p.setPen(QPen(QColor(0, 0, 0, 70), qMax<qreal>(1.0, w * 0.012)));
    p.setBrush(QColor("#FBF8F2"));
    p.drawRoundedRect(rect, radius, radius);

    // Coloured inner panel with a gradient
    QLinearGradient panel(inner.topLeft(), inner.bottomRight());
    if (isWild) {
        panel.setColorAt(0, QColor("#34343F"));
        panel.setColorAt(1, QColor("#121217"));
    } else {
        panel.setColorAt(0, base.lighter(122));
        panel.setColorAt(0.55, base);
        panel.setColorAt(1, base.darker(128));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(panel);
    p.drawPath(innerShape);

    p.save();
    p.setClipPath(innerShape);
    // Faint diagonal stripes
    if (!tiny) {
        p.setPen(QPen(QColor(255, 255, 255, 16), w * 0.025));
        qreal step = w * 0.12;
        for (qreal x = inner.left() - inner.height(); x < inner.right(); x += step) {
            p.drawLine(QPointF(x, inner.bottom()), QPointF(x + inner.height(), inner.top()));
        }
    }
    // Light reflection in the top-left corner
    QRadialGradient shine(inner.topLeft(), w * 0.9);
    shine.setColorAt(0, QColor(255, 255, 255, 70));
    shine.setColorAt(1, QColor(255, 255, 255, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(shine);
    p.drawRect(inner);
    p.restore();

    // Tilted oval in the middle
    QRectF ovalBox = inner.adjusted(w * 0.06, inner.height() * 0.15, -w * 0.06, -inner.height() * 0.15);
    p.save();
    p.translate(ovalBox.center());
    p.rotate(-24);
    QRectF oval(-ovalBox.width() / 2, -ovalBox.height() / 2, ovalBox.width(), ovalBox.height());
    if (isWild) {
        // Four colour quarters (or the chosen colour after being played).
        QPainterPath clip;
        clip.addEllipse(oval);
        p.save();
        p.setClipPath(clip);
        p.setPen(Qt::NoPen);
        if (card.color != CardColor::Wild) {
            p.setBrush(Theme::cardColor(card.color));
            p.drawRect(oval);
        } else {
            QColor quarter[4] = {Theme::CardRed, Theme::CardBlue, Theme::CardYellow, Theme::CardGreen};
            qreal hw = oval.width() / 2, hh = oval.height() / 2;
            p.setBrush(quarter[0]); p.drawRect(QRectF(oval.left(), oval.top(), hw, hh));
            p.setBrush(quarter[1]); p.drawRect(QRectF(0, oval.top(), hw, hh));
            p.setBrush(quarter[2]); p.drawRect(QRectF(oval.left(), 0, hw, hh));
            p.setBrush(quarter[3]); p.drawRect(QRectF(0, 0, hw, hh));
        }
        p.restore();
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 255, 255, 230), qMax<qreal>(1.0, w * 0.025)));
        p.drawEllipse(oval);
    } else {
        QRadialGradient white(QPointF(-oval.width() * 0.2, -oval.height() * 0.25), oval.width() * 0.9);
        white.setColorAt(0, QColor("#FFFFFF"));
        white.setColorAt(1, QColor("#E9E4DA"));
        p.setPen(QPen(base.darker(140), qMax<qreal>(0.8, w * 0.012)));
        p.setBrush(white);
        p.drawEllipse(oval);
    }
    p.restore();

    // Big symbol in the middle
    QColor dark("#15151B");
    QColor symbolColor = isWild ? QColor("#FFFFFF") : base;
    qreal symbolSize = w * (card.type == CardType::Number ? 0.56 : 0.46);
    drawOutlined(p, symbolPath(card, rect.center(), symbolSize, tiny), symbolColor, dark,
                 qMax<qreal>(0.8, w * 0.028));

    // Small symbols in two corners (skipped on mini cards)
    if (!tiny) {
        QPointF corner(inner.left() + w * 0.13, inner.top() + w * 0.15);
        QPainterPath small = symbolPath(card, corner, w * 0.19, true);
        drawOutlined(p, small, Qt::white, dark, w * 0.014);
        p.save();
        p.translate(rect.center());
        p.rotate(180);
        p.translate(-rect.center());
        drawOutlined(p, small, Qt::white, dark, w * 0.014);
        p.restore();
    }
    p.restore();
}
