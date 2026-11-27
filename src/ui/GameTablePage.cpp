// GameTablePage.cpp

#include "GameTablePage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QtMath>

#include "CardWidget.h"
#include "ColorPickerDialog.h"
#include "Theme.h"

namespace {
const QColor TurnGold("#F5C451");     // colour of the "whose turn" arrow and glow
}

// =====================================================================
// OpponentWidget
// =====================================================================

OpponentWidget::OpponentWidget(QWidget* parent)
    : QFrame(parent), cardCount_(0), isCurrent_(false), isOffline_(false),
      isComputer_(false), clashPending_(false), score_(0), pulse_(0)
{
    setFixedSize(232, 122);
    setAttribute(Qt::WA_TranslucentBackground);
}

void OpponentWidget::setInfo(const QString& name, int cardCount, bool isCurrent, bool isOffline,
                             bool isComputer, bool clashPending, int score)
{
    name_ = name;
    cardCount_ = cardCount;
    isCurrent_ = isCurrent;
    isOffline_ = isOffline;
    isComputer_ = isComputer;
    clashPending_ = clashPending;
    score_ = score;
    update();
}

void OpponentWidget::setPulse(qreal pulse)
{
    pulse_ = pulse;
    if (isCurrent_) {
        update();
    }
}

void OpponentWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QRectF box = rect().adjusted(5, 5, -5, -5);

    // Glow around the panel of the player whose turn it is
    if (isCurrent_) {
        for (int k = 4; k >= 1; k--) {
            QColor c = TurnGold;
            c.setAlpha(int((60 + 80 * pulse_) / k));
            p.setPen(QPen(c, 2.4));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(box.adjusted(-k, -k, k, k), 16 + k, 16 + k);
        }
    }

    QLinearGradient bg(box.topLeft(), box.bottomLeft());
    bg.setColorAt(0, QColor(26, 34, 31, 225));
    bg.setColorAt(1, QColor(12, 17, 15, 225));
    p.setPen(QPen(isCurrent_ ? TurnGold : QColor(255, 255, 255, 35), isCurrent_ ? 2.2 : 1));
    p.setBrush(bg);
    p.drawRoundedRect(box, 16, 16);

    // Avatar circle with the first letter of the name
    QRectF avatar(box.left() + 12, box.top() + 12, 40, 40);
    QLinearGradient av(avatar.topLeft(), avatar.bottomRight());
    av.setColorAt(0, isComputer_ ? QColor("#56708A") : QColor("#8B7CF6"));
    av.setColorAt(1, isComputer_ ? QColor("#2C3A48") : QColor("#4B3F86"));
    p.setPen(QPen(isCurrent_ ? TurnGold : QColor(255, 255, 255, 60), isCurrent_ ? 2.5 : 1.2));
    p.setBrush(av);
    p.drawEllipse(avatar);
    QFont f = font();
    f.setBold(true);
    f.setPixelSize(18);
    p.setFont(f);
    p.setPen(Theme::Text);
    p.drawText(avatar, Qt::AlignCenter, name_.left(1).toUpper());

    // Name and info line
    f.setPixelSize(15);
    p.setFont(f);
    p.drawText(QRectF(avatar.right() + 10, box.top() + 10, box.width() - 76, 22),
               Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(name_, Qt::ElideRight, int(box.width() - 76)));
    QFont small = font();
    small.setPixelSize(12);
    p.setFont(small);
    p.setPen(Theme::TextMuted);
    QString info = QString::number(cardCount_) + (cardCount_ == 1 ? " card" : " cards")
                   + "  ·  " + QString::number(score_) + " pts";
    if (isComputer_) {
        info += "  ·  CPU";
    }
    p.drawText(QRectF(avatar.right() + 10, box.top() + 32, box.width() - 76, 18),
               Qt::AlignLeft | Qt::AlignVCenter, info);

    // Fan of face-down mini cards (never shows the real cards)
    int shown = qMin(cardCount_, 12);
    QSize mini = CardWidget::cardSize(CardWidget::Size::Mini);
    qreal startX = box.left() + 14;
    for (int i = 0; i < shown; i++) {
        QRectF r(startX + i * 13, box.bottom() - mini.height() - 10, mini.width(), mini.height());
        CardWidget::paintCard(p, r, Card(), true);
    }

    // Badges
    if (isOffline_) {
        p.setPen(QColor("#FF8A8E"));
        p.setFont(small);
        p.drawText(box.adjusted(0, 0, -10, -8), Qt::AlignRight | Qt::AlignBottom, "offline");
    } else if (clashPending_ || cardCount_ == 1) {
        QRectF badge(box.right() - 70, box.bottom() - 30, 62, 22);
        p.setPen(Qt::NoPen);
        p.setBrush(clashPending_ ? Theme::Danger : Theme::CardYellow);
        p.drawRoundedRect(badge, 11, 11);
        p.setPen(QColor("#1B1E22"));
        QFont b = small;
        b.setBold(true);
        p.setFont(b);
        p.drawText(badge, Qt::AlignCenter, clashPending_ ? "NO CLASH" : "CLASH");
    }
    if (isCurrent_) {
        QRectF tag(box.right() - 58, box.top() + 10, 50, 20);
        p.setPen(Qt::NoPen);
        p.setBrush(TurnGold);
        p.drawRoundedRect(tag, 10, 10);
        p.setPen(QColor("#1B1E22"));
        QFont b = small;
        b.setBold(true);
        b.setPixelSize(11);
        p.setFont(b);
        p.drawText(tag, Qt::AlignCenter, "TURN");
    }
}

// =====================================================================
// TableSurface
// =====================================================================

TableSurface::TableSurface(QWidget* parent) : QFrame(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
}

void TableSurface::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = rect().adjusted(6, 6, -6, -6);
    qreal round = qMin<qreal>(110, r.height() / 2);

    // Shadow under the table
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 90));
    p.drawRoundedRect(r.translated(0, 5), round, round);

    // Dark wooden rim
    QLinearGradient wood(r.topLeft(), r.bottomLeft());
    wood.setColorAt(0, QColor("#5A3A26"));
    wood.setColorAt(1, QColor("#2E1D13"));
    p.setBrush(wood);
    p.drawRoundedRect(r, round, round);

    // Felt with a soft spotlight in the middle
    QRectF felt = r.adjusted(12, 12, -12, -12);
    QRadialGradient light(felt.center(), qMax(felt.width(), felt.height()) * 0.6);
    light.setColorAt(0, QColor("#1C8A64"));
    light.setColorAt(0.6, Theme::Table);
    light.setColorAt(1, QColor("#083A2C"));
    p.setBrush(light);
    p.drawRoundedRect(felt, round - 12, round - 12);

    // Thin decorative line on the felt
    p.setPen(QPen(QColor(255, 255, 255, 26), 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(felt.adjusted(16, 16, -16, -16), round - 28, round - 28);
}

// =====================================================================
// TurnArrow
// =====================================================================

TurnArrow::TurnArrow(QWidget* parent) : QWidget(parent), pulse_(0)
{
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_TranslucentBackground);
}

void TurnArrow::setTarget(const QRectF& from, const QRectF& to)
{
    from_ = from;
    to_ = to;
    update();
}

void TurnArrow::setPulse(qreal pulse)
{
    pulse_ = pulse;
    if (!to_.isEmpty()) {
        update();
    }
}

// How far we can go from the centre of 'r' in direction 'dir' before leaving it.
static qreal distanceToEdge(const QRectF& r, QPointF dir)
{
    qreal tx = qAbs(dir.x()) < 1e-6 ? 1e9 : (r.width() / 2) / qAbs(dir.x());
    qreal ty = qAbs(dir.y()) < 1e-6 ? 1e9 : (r.height() / 2) / qAbs(dir.y());
    return qMin(tx, ty);
}

void TurnArrow::paintEvent(QPaintEvent*)
{
    if (to_.isEmpty() || from_.isEmpty()) {
        return;
    }
    QPointF a = from_.center();
    QPointF b = to_.center();
    QPointF d = b - a;
    qreal length = qSqrt(d.x() * d.x() + d.y() * d.y());
    if (length < 1) {
        return;
    }
    QPointF dir = d / length;

    // Start just outside the piles, stop just before the target panel.
    qreal start = distanceToEdge(from_, dir) + 10;
    qreal end = length - distanceToEdge(to_, dir) - 12;
    qreal bounce = pulse_ * 8;                       // the arrow moves back and forth
    end -= 8 - bounce;
    if (end - start < 26) {
        return;
    }

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(a);
    p.rotate(qRadiansToDegrees(qAtan2(dir.y(), dir.x())));

    // Arrow shape along the x axis, from 'start' to 'end'
    qreal head = 24;
    qreal half = 6;
    QPolygonF shape;
    shape << QPointF(start, -half) << QPointF(end - head, -half) << QPointF(end - head, -half * 2.6)
          << QPointF(end, 0)
          << QPointF(end - head, half * 2.6) << QPointF(end - head, half) << QPointF(start, half);

    // Glow
    for (int k = 4; k >= 1; k--) {
        QColor c = TurnGold;
        c.setAlpha(int((35 + 35 * pulse_) / k));
        p.setPen(QPen(c, k * 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPolygon(shape);
    }
    QLinearGradient fill(QPointF(start, 0), QPointF(end, 0));
    QColor faint = TurnGold;
    faint.setAlpha(60);
    fill.setColorAt(0, faint);
    fill.setColorAt(1, TurnGold);
    p.setPen(QPen(QColor(60, 40, 0, 160), 1.5));
    p.setBrush(fill);
    p.drawPolygon(shape);
}
// =====================================================================
// DiscardPile
// =====================================================================

DiscardPile::DiscardPile(QWidget* parent) : QWidget(parent), popScale_(1.0)
{
    setFixedSize(176, 188);
    setAttribute(Qt::WA_TranslucentBackground);
    popAnimation_ = new QVariantAnimation(this);
    popAnimation_->setDuration(280);
    popAnimation_->setStartValue(1.0);
    popAnimation_->setKeyValueAt(0.4, 1.1);
    popAnimation_->setEndValue(1.0);
    connect(popAnimation_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        popScale_ = v.toReal();
        update();
    });
}

qreal DiscardPile::jitter(int cardId, int salt)
{
    // Simple integer hash: mixes the bits so nearby ids give very different results.
    quint32 h = quint32(cardId + 1) * 2654435761u ^ quint32(salt + 7) * 2246822519u;
    h ^= h >> 13;
    h *= 3266489917u;
    h ^= h >> 16;
    return (h % 2001) / 1000.0 - 1.0;
}

void DiscardPile::setCards(const std::vector<Card>& topFirst)
{
    cards_.assign(topFirst.begin(), topFirst.begin() + qMin<size_t>(topFirst.size(), 6));
    update();
}

void DiscardPile::setGlow(const QColor& color) { glow_ = color; update(); }

void DiscardPile::pop()
{
    popAnimation_->stop();
    popAnimation_->start();
}

qreal DiscardPile::angleOf(int index) const
{
    if (index >= static_cast<int>(cards_.size())) {
        return 0;
    }
    qreal maxAngle = index == 0 ? 12 : 24;    // the top card is a bit straighter
    return jitter(cards_[index].id, 1) * maxAngle;
}

QPointF DiscardPile::offsetOf(int index) const
{
    if (index >= static_cast<int>(cards_.size())) {
        return QPointF();
    }
    return QPointF(jitter(cards_[index].id, 2) * 9, jitter(cards_[index].id, 3) * 6);
}

qreal DiscardPile::topAngle() const { return angleOf(0); }

QPoint DiscardPile::topCenter() const
{
    return (QPointF(width() / 2.0, height() / 2.0) + offsetOf(0)).toPoint();
}

void DiscardPile::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QSize s = CardWidget::cardSize(CardWidget::Size::Large);
    QPointF middle(width() / 2.0, height() / 2.0);

    // Oldest card first, so the newest one ends up on top.
    for (int i = static_cast<int>(cards_.size()) - 1; i >= 0; i--) {
        QPointF c = middle + offsetOf(i);
        QRectF rect(c.x() - s.width() / 2.0, c.y() - s.height() / 2.0, s.width(), s.height());
        qreal radius = rect.width() * 0.12;
        p.save();
        p.translate(c);
        p.rotate(angleOf(i));
        if (i == 0) {
            p.scale(popScale_, popScale_);
        }
        p.translate(-c);
        // Shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, i == 0 ? 70 : 45));
        p.drawRoundedRect(rect.translated(1, 3), radius, radius);
        // Glow in the active colour around the top card
        if (i == 0 && glow_.isValid()) {
            for (int k = 4; k >= 1; k--) {
                QColor g = glow_;
                g.setAlpha(150 / k);
                p.setPen(QPen(g, 2.2));
                p.setBrush(Qt::NoBrush);
                qreal grow = k * 1.7;
                p.drawRoundedRect(rect.adjusted(-grow, -grow, grow, grow), radius + grow, radius + grow);
            }
        }
        CardWidget::paintCard(p, rect, cards_[i], false);
        // Older cards are a little darker, so the top card stands out
        if (i > 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, qMin(150, 30 + i * 22)));
            p.drawRoundedRect(rect, radius, radius);
        }
        p.restore();
    }
}

// =====================================================================
// FlyingCard: a card that is being thrown across the table
// =====================================================================

class FlyingCard : public QWidget {
public:
    FlyingCard(const Card& card, bool faceDown, QWidget* parent)
        : QWidget(parent), card_(card), faceDown_(faceDown), angle_(0), scale_(1)
    {
        setFixedSize(190, 190);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_TranslucentBackground);
    }
    void setPose(qreal angle, qreal scale)
    {
        angle_ = angle;
        scale_ = scale;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QSize s = CardWidget::cardSize(CardWidget::Size::Large);
        QPointF c(width() / 2.0, height() / 2.0);
        p.translate(c);
        p.rotate(angle_);
        p.scale(scale_, scale_);
        QRectF rect(-s.width() / 2.0, -s.height() / 2.0, s.width(), s.height());
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 80));
        p.drawRoundedRect(rect.translated(4, 10), 11, 11);     // shadow far below: card is "in the air"
        CardWidget::paintCard(p, rect, card_, faceDown_);
    }

private:
    Card card_;
    bool faceDown_;
    qreal angle_;
    qreal scale_;
};

// =====================================================================
// HandArea
// =====================================================================

HandArea::HandArea(QWidget* parent) : QWidget(parent)
{
    setAutoFillBackground(false);           // see-through: the page background shows
    setFixedHeight(CardWidget::widgetSize(CardWidget::Size::Large).height());
}

void HandArea::setCards(const QList<CardWidget*>& cards)
{
    for (CardWidget* old : cards_) {
        old->hide();
        old->deleteLater();          // safe even if the click came from this card
    }
    cards_ = cards;
    for (CardWidget* w : cards_) {
        w->setParent(this);
        w->show();
    }
    // Smallest width that still shows every card well; wider hands scroll.
    int cardWidth = CardWidget::widgetSize(CardWidget::Size::Large).width();
    int minStep = 52;
    setMinimumWidth(cards_.isEmpty() ? 0 : cardWidth + minStep * (cards_.size() - 1) + 8);
    placeCards();
}

void HandArea::paintEvent(QPaintEvent*)
{
    // A glass tray the cards stand on
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF tray(2, 46, width() - 4, height() - 48);
    QLinearGradient glass(tray.topLeft(), tray.bottomLeft());
    glass.setColorAt(0, QColor(255, 255, 255, 34));
    glass.setColorAt(1, QColor(255, 255, 255, 8));
    p.setPen(QPen(QColor(255, 255, 255, 45), 1));
    p.setBrush(glass);
    p.drawRoundedRect(tray, 22, 22);
    p.setPen(QPen(QColor(255, 255, 255, 90), 1.2));
    p.drawLine(QPointF(tray.left() + 22, tray.top() + 0.5), QPointF(tray.right() - 22, tray.top() + 0.5));
}

void HandArea::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    placeCards();
}

void HandArea::placeCards()
{
    int n = cards_.size();
    if (n == 0) {
        return;
    }
    int cardWidth = cards_.first()->width();
    // Normal step: cards side by side. With many cards the step shrinks, so
    // the cards overlap like a fan held in the hand (but never below 52 px).
    int step = cardWidth - 6;
    if (n > 1) {
        step = qMin(step, (width() - 8 - cardWidth) / (n - 1));
        step = qMax(step, 52);
    }
    int total = cardWidth + step * (n - 1);
    int x = qMax(4, (width() - total) / 2);
    for (int i = 0; i < n; i++) {
        cards_[i]->move(x + i * step, 0);
        cards_[i]->raise();          // later cards lie on top of earlier ones
    }
}

// =====================================================================
// GameTablePage
// =====================================================================

GameTablePage::GameTablePage(GameController* controller, QWidget* parent)
    : QWidget(parent), controller_(controller), selectedCardId_(-1),
      lastTopCardId_(-1), lastDiscardSize_(0), lastMatchStart_(-1), hasPlayedFrom_(false), animationsRunning_(0)
{
    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(14);

    auto* main = new QVBoxLayout;
    main->setSpacing(8);
    root->addLayout(main, 1);

    // ---------------- Top bar ----------------
    auto* topBar = new QHBoxLayout;
    turnLabel_ = new QLabel;
    turnLabel_->setObjectName("sectionTitle");
    directionLabel_ = new QLabel;
    directionLabel_->setObjectName("muted");
    colorDot_ = new QLabel;
    colorDot_->setFixedSize(16, 16);
    colorLabel_ = new QLabel;
    timerLabel_ = new QLabel;
    timerLabel_->setMinimumWidth(70);
    timerLabel_->setAlignment(Qt::AlignCenter);
    historyButton_ = new QPushButton("History");
    historyButton_->setCheckable(true);
    historyButton_->setChecked(false);
    historyButton_->setToolTip("Show or hide the move history");
    inspectorButton_ = new QPushButton("Inspector");
    inspectorButton_->setToolTip("Show the data structures behind this match");
    pauseButton_ = new QPushButton("Pause");
    topBar->addWidget(turnLabel_);
    topBar->addSpacing(16);
    topBar->addWidget(directionLabel_);
    topBar->addStretch();
    topBar->addWidget(new QLabel("Colour"));
    topBar->addWidget(colorDot_);
    topBar->addWidget(colorLabel_);
    topBar->addSpacing(12);
    topBar->addWidget(timerLabel_);
    topBar->addWidget(historyButton_);
    topBar->addWidget(inspectorButton_);
    topBar->addWidget(pauseButton_);
    main->addLayout(topBar);

    // ---------------- Table ----------------
    table_ = new TableSurface;
    table_->setMinimumHeight(270);          // small enough for a 720-pixel-high screen
    auto* grid = new QGridLayout(table_);
    grid->setContentsMargins(34, 22, 34, 22);
    opponentLeft_ = new OpponentWidget;
    opponentTop_ = new OpponentWidget;
    opponentRight_ = new OpponentWidget;
    grid->addWidget(opponentTop_, 0, 1, Qt::AlignHCenter | Qt::AlignTop);
    grid->addWidget(opponentLeft_, 1, 0, Qt::AlignLeft | Qt::AlignVCenter);
    grid->addWidget(opponentRight_, 1, 2, Qt::AlignRight | Qt::AlignVCenter);

    auto* center = new QWidget;
    center->setAttribute(Qt::WA_TranslucentBackground);
    auto* centerLayout = new QVBoxLayout(center);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(2);
    piles_ = new QWidget;
    piles_->setAttribute(Qt::WA_TranslucentBackground);
    auto* piles = new QHBoxLayout(piles_);
    piles->setContentsMargins(0, 0, 0, 0);
    piles->setSpacing(22);
    drawPileCard_ = new CardWidget(Card(), CardWidget::Size::Large);
    drawPileCard_->setFaceDown(true);
    drawPileCard_->setToolTip("Draw a card");
    discardCard_ = new DiscardPile;
    piles->addWidget(drawPileCard_);
    piles->addWidget(discardCard_);
    centerLayout->addWidget(piles_, 0, Qt::AlignHCenter);
    drawCountLabel_ = new QLabel;
    drawCountLabel_->setObjectName("muted");
    drawCountLabel_->setAlignment(Qt::AlignCenter);
    centerLayout->addWidget(drawCountLabel_);
    statusLabel_ = new QLabel;
    statusLabel_->setAlignment(Qt::AlignCenter);
    statusLabel_->setStyleSheet("color: #FFB3B5; font-size: 14px; font-weight: 700;");
    centerLayout->addWidget(statusLabel_);
    grid->addWidget(center, 1, 1, Qt::AlignCenter);
    grid->setRowStretch(1, 1);
    grid->setColumnStretch(1, 1);
    main->addWidget(table_, 1);

    // ---------------- Turn bar: what to do now + buttons ----------------
    // It sits right above the hand, so the player sees at once whether it is
    // their turn and which button to press.
    turnBar_ = new QFrame;
    turnBar_->setObjectName("turnBar");
    auto* barLayout = new QHBoxLayout(turnBar_);
    barLayout->setContentsMargins(16, 8, 12, 8);
    barLayout->setSpacing(10);
    auto* barText = new QVBoxLayout;
    barText->setSpacing(0);
    turnHint_ = new QLabel;
    turnHint_->setStyleSheet("background: transparent; font-size: 16px; font-weight: 800;");
    handTitle_ = new QLabel;
    handTitle_->setObjectName("muted");
    handTitle_->setStyleSheet("background: transparent;");
    barText->addWidget(turnHint_);
    barText->addWidget(handTitle_);
    barLayout->addLayout(barText, 1);

    playButton_ = new QPushButton("Play Card");
    playButton_->setObjectName("primary");
    drawButton_ = new QPushButton("Draw");
    passButton_ = new QPushButton("Pass");
    clashButton_ = new QPushButton("CLASH!");
    clashButton_->setObjectName("clash");
    for (QPushButton* b : {playButton_, drawButton_, passButton_, clashButton_}) {
        b->setMinimumHeight(42);
        b->setMinimumWidth(104);
    }
    barLayout->addWidget(drawButton_);
    barLayout->addWidget(passButton_);
    barLayout->addWidget(playButton_);
    barLayout->addSpacing(8);
    barLayout->addWidget(clashButton_);
    main->addWidget(turnBar_);

    // ---------------- Hand ----------------
    auto* handScroll = new QScrollArea;
    handScroll->setWidgetResizable(true);
    handScroll->setFixedHeight(CardWidget::widgetSize(CardWidget::Size::Large).height() + 16);
    handScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    handScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    handScroll->setFrameShape(QFrame::NoFrame);
    handScroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");
    handScroll->viewport()->setAutoFillBackground(false);
    handContainer_ = new HandArea;
    handScroll->setWidget(handContainer_);
    handContainer_->setAutoFillBackground(false);    // setWidget() turns it on; we want see-through
    main->addWidget(handScroll);

    // ---------------- Floating layers ----------------
    // Arrow that points at the player whose turn it is
    turnArrow_ = new TurnArrow(this);
    // Short messages ("You drew Red 5") float over the bottom of the table.
    toast_ = new QLabel(this);
    toast_->setAlignment(Qt::AlignCenter);
    toast_->setAttribute(Qt::WA_TransparentForMouseEvents);
    toast_->hide();
    toastTimer_ = new QTimer(this);
    toastTimer_->setSingleShot(true);
    connect(toastTimer_, &QTimer::timeout, toast_, [this]() { toast_->hide(); toast_->clear(); });

    // Breathing glow for the current player
    pulsePhase_ = 0;
    pulseTimer_ = new QTimer(this);
    pulseTimer_->setInterval(50);
    connect(pulseTimer_, &QTimer::timeout, this, &GameTablePage::onPulse);
    pulseTimer_->start();

    // ---------------- History panel (slides out from the right) ----------------
    // The history is always recorded in the doubly linked list; this panel
    // only shows it when the player presses "History".
    historyOpen_ = false;
    historyPanel_ = new QFrame(this);
    historyPanel_->setObjectName("panel");
    historyPanel_->setStyleSheet("QFrame#panel { background: #1B1E22; border: 1px solid #3A3F46;"
                                 " border-radius: 16px; }");
    historyPanel_->setFixedWidth(300);
    auto* historyLayout = new QVBoxLayout(historyPanel_);
    historyLayout->setContentsMargins(16, 14, 12, 14);
    auto* historyHeader = new QHBoxLayout;
    auto* historyTitle = new QLabel("Game History");
    historyTitle->setObjectName("sectionTitle");
    auto* closeHistory = new QPushButton(QString::fromUtf8("✕"));
    closeHistory->setToolTip("Hide the history");
    closeHistory->setFixedSize(34, 34);
    closeHistory->setStyleSheet("QPushButton { padding: 0; border-radius: 17px; }");
    historyHeader->addWidget(historyTitle);
    historyHeader->addStretch();
    historyHeader->addWidget(closeHistory);
    auto* historyHint = new QLabel("Doubly linked list, newest at the tail");
    historyHint->setObjectName("muted");
    historyHint->setWordWrap(true);
    historyList_ = new QListWidget;
    historyList_->setWordWrap(true);
    historyList_->setTextElideMode(Qt::ElideNone);
    historyList_->setResizeMode(QListView::Adjust);
    historyList_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    historyList_->setStyleSheet("QListWidget::item { padding: 5px 0px; }");
    historyLayout->addLayout(historyHeader);
    historyLayout->addWidget(historyHint);
    historyLayout->addWidget(historyList_, 1);
    historyPanel_->hide();
    connect(closeHistory, &QPushButton::clicked, historyButton_, [this]() {
        historyButton_->setChecked(false);
    });

    // ---------------- Pause overlay ----------------
    pauseOverlay_ = new QWidget(this);
    pauseOverlay_->setStyleSheet("background: rgba(10, 11, 13, 200);");
    auto* overlayLayout = new QVBoxLayout(pauseOverlay_);
    auto* pausePanel = new QFrame;
    pausePanel->setObjectName("panel");
    pausePanel->setStyleSheet("QFrame#panel { background: #1F2226; }");
    pausePanel->setFixedWidth(320);
    auto* pauseLayout = new QVBoxLayout(pausePanel);
    pauseLayout->setContentsMargins(24, 22, 24, 22);
    pauseLayout->setSpacing(10);
    auto* pauseTitle = new QLabel("Paused");
    pauseTitle->setObjectName("title");
    pauseTitle->setStyleSheet("background: transparent;");
    auto* resume = new QPushButton("Resume");
    resume->setObjectName("primary");
    auto* restart = new QPushButton("Restart Match");
    auto* quit = new QPushButton("Quit to Main Menu");
    quit->setObjectName("danger");
    pauseLayout->addWidget(pauseTitle, 0, Qt::AlignHCenter);
    pauseLayout->addWidget(resume);
    pauseLayout->addWidget(restart);
    pauseLayout->addWidget(quit);
    overlayLayout->addWidget(pausePanel, 0, Qt::AlignCenter);
    pauseOverlay_->hide();

    // ---------------- Connections ----------------
    connect(playButton_, &QPushButton::clicked, this, &GameTablePage::playSelected);
    connect(drawButton_, &QPushButton::clicked, controller_, &GameController::drawCard);
    connect(drawPileCard_, &CardWidget::clicked, controller_, [this]() {
        if (drawButton_->isEnabled()) {
            controller_->drawCard();
        }
    });
    connect(passButton_, &QPushButton::clicked, controller_, &GameController::passTurn);
    connect(clashButton_, &QPushButton::clicked, this, [this]() {
        controller_->callClash(controller_->viewerId());
    });
    connect(historyButton_, &QPushButton::toggled, this, &GameTablePage::setHistoryOpen);
    connect(pauseButton_, &QPushButton::clicked, this, &GameTablePage::showPauseMenu);
    connect(inspectorButton_, &QPushButton::clicked, this, &GameTablePage::inspectorRequested);
    connect(resume, &QPushButton::clicked, this, &GameTablePage::hidePauseMenu);
    connect(restart, &QPushButton::clicked, this, [this]() {
        pauseOverlay_->hide();
        emit restartRequested();
    });
    connect(quit, &QPushButton::clicked, this, [this]() {
        pauseOverlay_->hide();
        emit quitToMenuRequested();
    });

    connect(controller_, &GameController::stateChanged, this, &GameTablePage::refresh);
    connect(controller_, &GameController::notify, this, &GameTablePage::showNotification);
    connect(controller_, &GameController::timerTick, this, &GameTablePage::updateTimer);
    // A toast like "You drew Red 5" must not stay visible for the next player.
    connect(controller_, &GameController::handoverRequired, this, [this]() {
        toastTimer_->stop();
        toast_->hide();
        toast_->clear();
    });
}

void GameTablePage::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    pauseOverlay_->setGeometry(rect());
    turnArrow_->setGeometry(rect());
    placeToast();
    placeHistoryPanel(historyOpen_);
    // The layout moves the widgets a moment later; then aim the arrow again.
    QTimer::singleShot(0, this, &GameTablePage::updateTurnArrow);
}

// Where the history panel sits: inside the right edge when open, just
// outside the page (invisible) when closed.
void GameTablePage::placeHistoryPanel(bool open)
{
    historyPanel_->setFixedHeight(qMax(200, height() - 28));
    int x = open ? width() - historyPanel_->width() - 14 : width() + 10;
    historyPanel_->move(x, 14);
}

void GameTablePage::setHistoryOpen(bool open)
{
    historyOpen_ = open;
    historyPanel_->setFixedHeight(qMax(200, height() - 28));
    QPoint shown(width() - historyPanel_->width() - 14, 14);
    QPoint hidden(width() + 10, 14);
    historyPanel_->show();
    historyPanel_->raise();
    if (open) {
        historyList_->scrollToBottom();
    }
    if (!controller_->settings().animationsEnabled) {
        placeHistoryPanel(open);
        historyPanel_->setVisible(open);
        return;
    }
    auto* slide = new QPropertyAnimation(historyPanel_, "pos", this);
    slide->setDuration(controller_->settings().reducedMotion ? 120 : 260);
    slide->setStartValue(historyPanel_->isVisible() ? historyPanel_->pos() : (open ? hidden : shown));
    slide->setEndValue(open ? shown : hidden);
    slide->setEasingCurve(open ? QEasingCurve::OutCubic : QEasingCurve::InCubic);
    connect(slide, &QPropertyAnimation::finished, this, [this]() {
        if (!historyOpen_) {
            historyPanel_->hide();
        }
    });
    slide->start(QAbstractAnimation::DeleteWhenStopped);
}

void GameTablePage::placeToast()
{
    if (!toast_->isVisible()) {
        return;
    }
    toast_->adjustSize();
    QRect table = table_->geometry();
    int width = qMin(toast_->width(), table.width() - 40);
    toast_->resize(width, toast_->height());
    // Bottom-left corner of the table, away from the turn arrow in the middle
    toast_->move(table.left() + 44, table.bottom() - toast_->height() - 22);
    toast_->raise();
}

void GameTablePage::showPauseMenu()
{
    controller_->setPaused(true);
    pauseOverlay_->setGeometry(rect());
    pauseOverlay_->show();
    pauseOverlay_->raise();
}

void GameTablePage::hidePauseMenu()
{
    pauseOverlay_->hide();
    controller_->setPaused(false);
}

void GameTablePage::showNotification(const QString& text, bool ok)
{
    if (text.isEmpty()) {
        return;
    }
    toast_->setText(text);
    toast_->setStyleSheet(QString("QLabel { background: %1; color: %2; border: 1px solid %3;"
                                  " border-radius: 12px; padding: 7px 16px; font-weight: 700; }")
                              .arg(ok ? "rgba(16, 30, 24, 235)" : "rgba(58, 35, 38, 240)",
                                   ok ? "#BFF0D8" : "#FFB3B5", ok ? "#2F6B52" : "#7A3A3F"));
    toast_->show();
    placeToast();
    toastTimer_->start(controller_->settings().reducedMotion ? 2500 : 3800);
}

void GameTablePage::updateTimer(int secondsLeft)
{
    if (controller_->settings().turnSeconds <= 0) {
        timerLabel_->setText("No timer");
        timerLabel_->setStyleSheet("color: #9AA39E;");
        return;
    }
    timerLabel_->setText(QString::number(qMax(0, secondsLeft)) + " s");
    timerLabel_->setStyleSheet(secondsLeft <= 5 ? "color: #FF8A8E; font-weight: 700;"
                                                : "color: #F2EDE4; font-weight: 600;");
}

void GameTablePage::refresh()
{
    if (!controller_->hasMatch()) {
        return;
    }
    const GameEngine& e = controller_->engine();
    int viewer = controller_->viewerId();
    int current = e.currentPlayerId();
    bool myTurn = controller_->isViewersTurn();

    // ---- Top bar ----
    QString currentName = controller_->playerName(current);
    if (e.phase() != GamePhase::Playing) {
        turnLabel_->setText("Match over");
    } else if (myTurn) {
        turnLabel_->setText("Your turn, " + currentName);
    } else {
        turnLabel_->setText(currentName + "'s turn");
    }
    directionLabel_->setText(e.isClockwise() ? QString::fromUtf8("↻  Clockwise")
                                             : QString::fromUtf8("↺  Counter-clockwise"));
    QColor active = Theme::cardColor(e.activeColor());
    colorDot_->setStyleSheet(QString("background: %1; border-radius: 8px;").arg(active.name()));
    colorLabel_->setText(Theme::cardColorName(e.activeColor()));
    if (controller_->isComputer(current)) {
        timerLabel_->setText("CPU");
        timerLabel_->setStyleSheet("color: #9AA39E;");
    } else {
        updateTimer(controller_->secondsLeft());
    }

    // ---- Piles ----
    Card top;
    std::vector<Card> pile = e.discardPile().toVectorTopFirst();
    if (animationsRunning_ == 0) {
        discardCard_->setCards(pile);
    }
    // A glow in the active colour, so a colour chosen with a wild card is easy to see
    discardCard_->setGlow(e.phase() == GamePhase::Playing ? active : QColor());
    int drawSize = static_cast<int>(e.drawPile().size());
    drawPileCard_->setStackDepth(drawSize == 0 ? 0 : qMin(3, 1 + drawSize / 25));
    // Under the piles: the last card that was played (read from the history list's tail)
    QString lastMove;
    for (const HistoryNode* n = e.history().tail(); n != nullptr; n = n->prev) {
        if (n->record.action == "PLAY") {
            lastMove = QString::fromStdString(n->record.playerName) + " played "
                       + QString::fromStdString(n->record.cardInfo);
            break;
        }
    }
    drawCountLabel_->setText((lastMove.isEmpty() ? QString() : "Last: " + lastMove + "  ·  ")
                             + QString::number(drawSize) + " in deck");
    if (e.pendingDraw() > 0) {
        statusLabel_->setText("Stacked penalty: +" + QString::number(e.pendingDraw()));
        statusLabel_->show();
    } else {
        statusLabel_->clear();
        statusLabel_->hide();
    }

    updateOpponents();
    buildHand();
    updateHistory();
    animateChanges();

    // ---- Buttons (the engine checks everything again anyway) ----
    std::vector<int> playable = e.playableCardIds(viewer);
    bool selectedPlayable = false;
    for (int id : playable) {
        if (id == selectedCardId_) {
            selectedPlayable = true;
        }
    }
    bool active_ = myTurn && !controller_->isPaused();
    playButton_->setEnabled(active_ && selectedPlayable);
    drawButton_->setEnabled(active_ && e.canDraw(viewer));
    drawPileCard_->setInteractive(active_ && e.canDraw(viewer));
    passButton_->setEnabled(active_ && e.canPass(viewer));
    bool clashNow = (active_ && e.handCount(viewer) == 2 && !playable.empty())
                    || (e.clashPendingPlayerId() == viewer && e.phase() == GamePhase::Playing);
    clashButton_->setEnabled(clashNow);
    pauseButton_->setEnabled(e.phase() == GamePhase::Playing);
    // Hint: make the deck glow when no card in the hand fits
    bool mustDraw = active_ && e.canDraw(viewer) && playable.empty();
    drawPileCard_->setGlow(mustDraw ? TurnGold : QColor());

    updateTurnBar();
    QTimer::singleShot(0, this, &GameTablePage::updateTurnArrow);
}

void GameTablePage::updateTurnBar()
{
    const GameEngine& e = controller_->engine();
    int viewer = controller_->viewerId();
    int current = e.currentPlayerId();
    bool myTurn = controller_->isViewersTurn() && e.phase() == GamePhase::Playing;
    QString currentName = controller_->playerName(current);

    QString hint;
    if (e.phase() != GamePhase::Playing) {
        hint = "Match over";
    } else if (!myTurn) {
        hint = controller_->isComputer(current) ? currentName + " (computer) is thinking..."
                                                : "Waiting for " + currentName + "...";
    } else if (controller_->isPaused()) {
        hint = "Paused";
    } else if (e.canPass(viewer)) {
        hint = QString::fromUtf8("Your turn  ·  play the card you drew, or press Pass");
    } else if (e.playableCardIds(viewer).empty()) {
        hint = QString::fromUtf8("Your turn  ·  no card fits, press Draw");
    } else if (selectedCardId_ != -1) {
        hint = QString::fromUtf8("Your turn  ·  press Play Card (or double-click the card)");
    } else {
        hint = QString::fromUtf8("Your turn!  Pick a glowing card");
    }
    turnHint_->setText(hint);

    // Gold bar when it is your turn, quiet grey bar otherwise
    if (myTurn) {
        turnBar_->setStyleSheet(
            "QFrame#turnBar { border: 2px solid #F5C451; border-radius: 18px;"
            " background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
            " stop:0 rgba(245, 196, 81, 70), stop:1 rgba(255, 255, 255, 12)); }");
        turnHint_->setStyleSheet("background: transparent; color: #F5C451; font-size: 16px; font-weight: 800;");
    } else {
        turnBar_->setStyleSheet(
            "QFrame#turnBar { border: 1px solid rgba(255, 255, 255, 40); border-radius: 18px;"
            " background: rgba(255, 255, 255, 14); }");
        turnHint_->setStyleSheet("background: transparent; color: #C9CFCB; font-size: 16px; font-weight: 700;");
    }
}

void GameTablePage::updateTurnArrow()
{
    turnArrow_->setGeometry(rect());
    if (!controller_->hasMatch() || controller_->engine().phase() != GamePhase::Playing) {
        turnArrow_->setTarget(QRectF(), QRectF());
        return;
    }
    // Rectangle around both piles, in page coordinates
    QRectF from(drawPileCard_->mapTo(this, QPoint(0, 0)), drawPileCard_->size());
    from = from.united(QRectF(discardCard_->mapTo(this, QPoint(0, 0)), discardCard_->size()));
    from = from.united(QRectF(drawCountLabel_->mapTo(this, QPoint(0, 0)), drawCountLabel_->size()));
    from.adjust(6, 14, -6, 0);

    QRectF to;
    int current = controller_->engine().currentPlayerId();
    if (controller_->isViewersTurn()) {
        to = QRectF(turnBar_->mapTo(this, QPoint(0, 0)), turnBar_->size());
    } else if (QWidget* panel = opponentWidgetFor(current)) {
        to = QRectF(panel->mapTo(this, QPoint(0, 0)), panel->size());
    }
    turnArrow_->setTarget(from, to);
    turnArrow_->raise();
    if (toast_->isVisible()) {
        toast_->raise();
    }
    if (pauseOverlay_->isVisible()) {
        pauseOverlay_->raise();
    }
}

void GameTablePage::onPulse()
{
    if (!isVisible()) {
        return;
    }
    qreal pulse = 0.6;
    if (controller_->settings().animationsEnabled && !controller_->settings().reducedMotion) {
        pulsePhase_ += 0.16;
        pulse = 0.5 + 0.5 * qSin(pulsePhase_);
    }
    turnArrow_->setPulse(pulse);
    for (OpponentWidget* w : {opponentLeft_, opponentTop_, opponentRight_}) {
        w->setPulse(pulse);
    }
}

void GameTablePage::updateOpponents()
{
    const GameEngine& e = controller_->engine();
    std::vector<Player> players = e.players().toVector();
    int viewer = controller_->viewerId();

    // Opponents in seat order, starting after the viewer (clockwise seating).
    int viewerIndex = 0;
    for (int i = 0; i < static_cast<int>(players.size()); i++) {
        if (players[i].id == viewer) {
            viewerIndex = i;
        }
    }
    std::vector<Player> opponents;
    for (int step = 1; step < static_cast<int>(players.size()); step++) {
        opponents.push_back(players[(viewerIndex + step) % players.size()]);
    }

    // Arrange by player count: 1 -> top, 2 -> left + right, 3 -> left, top, right
    OpponentWidget* seatWidgets[3] = {nullptr, nullptr, nullptr};
    if (opponents.size() == 1) {
        seatWidgets[0] = opponentTop_;
    } else if (opponents.size() == 2) {
        seatWidgets[0] = opponentLeft_;
        seatWidgets[1] = opponentRight_;
    } else {
        seatWidgets[0] = opponentLeft_;
        seatWidgets[1] = opponentTop_;
        seatWidgets[2] = opponentRight_;
    }
    opponentLeft_->setVisible(false);
    opponentTop_->setVisible(false);
    opponentRight_->setVisible(false);
    for (int i = 0; i < static_cast<int>(opponents.size()) && i < 3; i++) {
        const Player& p = opponents[i];
        seatWidgets[i]->setVisible(true);
        seatWidgets[i]->setProperty("playerId", p.id);
        seatWidgets[i]->setInfo(QString::fromStdString(p.name), e.handCount(p.id),
                          p.id == e.currentPlayerId() && e.phase() == GamePhase::Playing,
                          p.status == PlayerStatus::Disconnected, controller_->isComputer(p.id),
                          e.clashPendingPlayerId() == p.id, p.score);
    }
}

void GameTablePage::buildHand()
{
    const GameEngine& e = controller_->engine();
    int viewer = controller_->viewerId();
    const SinglyLinkedList* hand = e.handOf(viewer);

    if (hand == nullptr) {
        handContainer_->setCards({});
        return;
    }

    bool myTurn = controller_->isViewersTurn() && !controller_->isPaused();
    std::vector<int> playable = e.playableCardIds(viewer);
    auto isPlayable = [&playable](int id) {
        for (int p : playable) {
            if (p == id) return true;
        }
        return false;
    };
    if (!hand->contains(selectedCardId_) || !myTurn) {
        selectedCardId_ = -1;
    }

    const PlayerNode* me = e.players().searchPlayer(viewer);
    handTitle_->setText("Your hand: " + QString::number(hand->count()) + " cards  ·  "
                        + (me ? QString::number(me->player.score) : "0") + " points"
                        + "  (singly linked list, head on the left)");

    QList<CardWidget*> widgets;
    std::vector<Card> cards = hand->toVector();
    for (const Card& card : cards) {
        auto* w = new CardWidget(card, CardWidget::Size::Large);
        bool canPlay = isPlayable(card.id);
        w->setInteractive(myTurn);
        w->setPlayable(!myTurn || !controller_->settings().showPlayableHints || canPlay);
        w->setSelected(card.id == selectedCardId_);
        if (myTurn && canPlay && controller_->settings().showPlayableHints) {
            w->setGlow(TurnGold);             // this card can be played now
        }
        w->setToolTip(QString::fromStdString(card.toString()) + (myTurn && !canPlay ? " (cannot be played now)" : ""));
        connect(w, &CardWidget::clicked, this, &GameTablePage::onCardClicked);
        connect(w, &CardWidget::doubleClicked, this, &GameTablePage::onCardDoubleClicked);
        widgets.append(w);
    }
    handContainer_->setCards(widgets);
}

void GameTablePage::updateHistory()
{
    const DoublyLinkedList& history = controller_->engine().history();
    historyList_->clear();
    // Forward traversal: head -> tail using the next pointers.
    for (const HistoryNode* node = history.head(); node != nullptr; node = node->next) {
        const MoveRecord& r = node->record;
        QString text = "#" + QString::number(r.moveId) + "  " + QString::fromStdString(r.playerName)
                       + "  " + QString::fromStdString(r.action);
        // Never reveal which card was drawn by someone else.
        bool hideCard = r.action == "DRAW" && r.playerId != controller_->viewerId()
                        && r.cardInfo == "1 card";
        if (!r.cardInfo.empty() && !hideCard) {
            text += "  " + QString::fromStdString(r.cardInfo);
        }
        historyList_->addItem(text);
    }
    historyList_->scrollToBottom();
}

void GameTablePage::onCardClicked(int cardId)
{
    selectedCardId_ = (selectedCardId_ == cardId) ? -1 : cardId;
    refresh();
}

void GameTablePage::onCardDoubleClicked(int cardId)
{
    selectedCardId_ = cardId;
    playSelected();
}

void GameTablePage::playSelected()
{
    if (selectedCardId_ == -1 || !controller_->hasMatch()) {
        showNotification("Select a card first.", false);
        return;
    }
    const SinglyLinkedList* hand = controller_->engine().handOf(controller_->viewerId());
    const Card* card = hand ? hand->searchById(selectedCardId_) : nullptr;
    if (card == nullptr) {
        return;
    }
    CardColor color = CardColor::Wild;
    if (card->isWild()) {
        // Only ask for a colour if the move itself is allowed.
        std::vector<int> playable = controller_->engine().playableCardIds(controller_->viewerId());
        bool ok = false;
        for (int id : playable) {
            ok = ok || id == selectedCardId_;
        }
        if (ok) {
            color = ColorPickerDialog::pick(this);
            if (color == CardColor::Wild) {
                return;                       // cancelled
            }
        }
    }
    // Remember where the card was, so it can fly from there to the pile.
    for (CardWidget* w : handContainer_->cards()) {
        if (w->card().id == selectedCardId_) {
            playedFrom_ = centerOf(w);
            hasPlayedFrom_ = true;
        }
    }
    int id = selectedCardId_;
    selectedCardId_ = -1;
    controller_->playCard(id, color);
}

// =====================================================================
// Animations
// =====================================================================

int GameTablePage::animationMs() const
{
    return controller_->settings().reducedMotion ? 140 : 340;
}

QPoint GameTablePage::centerOf(QWidget* widget) const
{
    return widget->mapTo(const_cast<GameTablePage*>(this), widget->rect().center());
}

QWidget* GameTablePage::opponentWidgetFor(int playerId)
{
    // The opponent panels are filled in seat order after the viewer; find the
    // panel by name (names are unique in a match).
    QString name = controller_->playerName(playerId);
    for (OpponentWidget* w : {opponentLeft_, opponentTop_, opponentRight_}) {
        if (w->isVisible() && w->property("playerId").toInt() == playerId) {
            return w;
        }
    }
    Q_UNUSED(name);
    return nullptr;
}

void GameTablePage::animateCard(const Card& card, bool faceDown, QPoint from, QPoint to,
                                std::function<void()> onFinished, qreal endAngle)
{
    auto* flying = new FlyingCard(card, faceDown, this);
    QPointF offset(flying->width() / 2.0, flying->height() / 2.0);
    flying->move((from - offset.toPoint()));
    flying->show();
    flying->raise();

    // The card flies on a curve (a quadratic Bezier): it rises a little in the
    // middle of the trip, spins a bit and gets bigger while it is "in the air",
    // then lands crooked on the pile, like a card thrown onto a real table.
    QPointF start = from;
    QPointF end = to;
    QPointF control = (start + end) / 2 - QPointF(0, 70);
    qreal startAngle = endAngle + DiscardPile::jitter(card.id, 9) * 35;

    auto* animation = new QVariantAnimation(flying);
    animation->setDuration(animationMs() + 120);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QVariantAnimation::valueChanged, flying,
            [flying, start, control, end, offset, startAngle, endAngle](const QVariant& value) {
        qreal t = value.toReal();
        QPointF point = (1 - t) * (1 - t) * start + 2 * (1 - t) * t * control + t * t * end;
        flying->move((point - offset).toPoint());
        qreal lift = 4 * t * (1 - t);                    // 0 at start and end, 1 in the middle
        flying->setPose(startAngle + (endAngle - startAngle) * t, 1.0 + 0.12 * lift);
    });
    animationsRunning_++;
    connect(animation, &QVariantAnimation::finished, this, [this, flying, onFinished]() {
        animationsRunning_--;
        if (onFinished) {
            onFinished();
        }
        flying->deleteLater();
    });
    animation->start();
}

void GameTablePage::animateChanges()
{
    const GameEngine& e = controller_->engine();
    Card top;
    bool hasTop = e.topCard(top);
    bool enabled = controller_->settings().animationsEnabled && isVisible();
    if (e.stats().startTimeMs != lastMatchStart_) {
        // New match or rematch: remember the state, nothing to animate yet.
        lastMatchStart_ = e.stats().startTimeMs;
        lastTopCardId_ = -1;
        lastHandCounts_.clear();
    }

    // ---- A card was played: fly it to the discard pile ----
    if (hasTop && top.id != lastTopCardId_ && e.discardPile().size() > lastDiscardSize_
        && lastTopCardId_ != -1 && enabled) {
        QPoint from = centerOf(drawPileCard_);
        if (hasPlayedFrom_) {
            from = playedFrom_;
        } else {
            // Played by an opponent: start at their panel.
            for (const HistoryNode* n = e.history().tail(); n != nullptr; n = n->prev) {
                if (n->record.action == "PLAY") {
                    QWidget* panel = opponentWidgetFor(n->record.playerId);
                    if (panel != nullptr) {
                        from = centerOf(panel);
                    }
                    break;
                }
            }
        }
        // Show the pile without the new card until the thrown card lands.
        std::vector<Card> pile = e.discardPile().toVectorTopFirst();
        std::vector<Card> before(pile.begin() + 1, pile.end());
        discardCard_->setCards(before);
        DiscardPile probe;                           // where and how crooked the new card will lie
        probe.setCards(pile);
        QPoint landing = discardCard_->mapTo(this, probe.topCenter());
        animateCard(top, false, from, landing, [this, pile]() {
            discardCard_->setCards(pile);
            discardCard_->pop();                      // small bounce when it lands
        }, probe.topAngle());
    }
    hasPlayedFrom_ = false;

    // ---- Cards were drawn: fly face-down cards from the draw pile ----
    std::vector<Player> players = e.players().toVector();
    for (const Player& p : players) {
        int now = e.handCount(p.id);
        int before = lastHandCounts_.value(p.id, now);
        if (enabled && now > before && lastTopCardId_ != -1) {
            QWidget* target = p.id == controller_->viewerId() ? handContainer_ : opponentWidgetFor(p.id);
            if (target != nullptr) {
                int shown = qMin(now - before, 4);
                for (int i = 0; i < shown; i++) {
                    QTimer::singleShot(i * 90, this, [this, target]() {
                        animateCard(Card(), true, centerOf(drawPileCard_), centerOf(target), nullptr);
                    });
                }
            }
        }
        lastHandCounts_[p.id] = now;
    }

    lastTopCardId_ = hasTop ? top.id : -1;
    lastDiscardSize_ = e.discardPile().size();
}
