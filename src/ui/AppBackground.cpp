// AppBackground.cpp

#include "AppBackground.h"

#include <QPainter>
#include <QRadialGradient>
#include <QResizeEvent>

AppBackground::AppBackground(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);     // we paint every pixel ourselves
}

void AppBackground::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    renderCache();
}

void AppBackground::renderCache()
{
    if (width() <= 0 || height() <= 0) {
        return;
    }
    qreal ratio = devicePixelRatioF();
    cache_ = QPixmap(size() * ratio);
    cache_.setDevicePixelRatio(ratio);

    QPainter p(&cache_);
    p.setRenderHint(QPainter::Antialiasing);
    QRectF r = rect();

    // 1) Deep night-blue base
    QLinearGradient base(r.topLeft(), r.bottomRight());
    base.setColorAt(0, QColor("#0B0D1E"));
    base.setColorAt(0.5, QColor("#121029"));
    base.setColorAt(1, QColor("#070912"));
    p.fillRect(r, base);

    // 2) "Aurora": big soft blobs of colour that glow through the glass panels
    struct Spot { qreal x, y, radius; QColor color; };
    Spot spots[5] = {
        {0.12, 0.10, 0.55, QColor(124, 92, 255, 150)},   // violet, top left
        {0.88, 0.22, 0.45, QColor(34, 211, 238, 85)},    // cyan, top right
        {0.20, 0.95, 0.50, QColor(255, 79, 163, 80)},    // pink, bottom left
        {0.90, 0.92, 0.55, QColor(31, 191, 143, 90)},    // emerald, bottom right
        {0.55, 0.45, 0.35, QColor(90, 70, 220, 45)},     // soft glow in the middle
    };
    for (const Spot& s : spots) {
        QPointF c(r.width() * s.x, r.height() * s.y);
        qreal radius = qMax(r.width(), r.height()) * s.radius;
        QRadialGradient g(c, radius);
        QColor mid = s.color;
        mid.setAlpha(s.color.alpha() / 3);
        QColor clear = s.color;
        clear.setAlpha(0);
        g.setColorAt(0, s.color);
        g.setColorAt(0.45, mid);
        g.setColorAt(1, clear);
        p.fillRect(r, g);
    }

    // 3) A few thin diagonal light streaks
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 3; i++) {
        qreal x = r.width() * (0.25 + i * 0.28);
        QLinearGradient streak(QPointF(x, 0), QPointF(x + 160, 0));
        streak.setColorAt(0, QColor(255, 255, 255, 0));
        streak.setColorAt(0.5, QColor(255, 255, 255, 9));
        streak.setColorAt(1, QColor(255, 255, 255, 0));
        QPolygonF band;
        band << QPointF(x, 0) << QPointF(x + 160, 0)
             << QPointF(x + 160 - r.height() * 0.6, r.height()) << QPointF(x - r.height() * 0.6, r.height());
        p.setBrush(streak);
        p.drawPolygon(band);
    }

    // 4) Faint dot grid
    p.setBrush(QColor(255, 255, 255, 12));
    const int gap = 28;
    for (int y = gap / 2; y < height(); y += gap) {
        for (int x = gap / 2; x < width(); x += gap) {
            p.drawEllipse(QPointF(x, y), 1.0, 1.0);
        }
    }

    // 5) Dark edges (vignette) so the eye goes to the middle
    QRadialGradient vignette(r.center(), qMax(r.width(), r.height()) * 0.8);
    vignette.setColorAt(0.55, QColor(0, 0, 0, 0));
    vignette.setColorAt(1, QColor(0, 0, 0, 130));
    p.fillRect(r, vignette);
}

void AppBackground::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    if (cache_.isNull()) {
        renderCache();
    }
    p.drawPixmap(0, 0, cache_);
}
