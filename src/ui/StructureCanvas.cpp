// StructureCanvas.cpp

#include "StructureCanvas.h"

#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QTimer>
#include <QtMath>

#include "Theme.h"

StructureCanvas::StructureCanvas(QWidget* parent)
    : QWidget(parent), layout_(Layout::Singly), clockwise_(true)
{
    updateSize();
}

void StructureCanvas::setStructure(Layout layout, const std::vector<VisualNode>& nodes,
                                   const QString& emptyText, bool clockwise)
{
    layout_ = layout;
    nodes_ = nodes;
    emptyText_ = emptyText;
    clockwise_ = clockwise;
    updateSize();
    update();
    // Wait until the scroll area has applied the new size, then scroll.
    QTimer::singleShot(0, this, &StructureCanvas::scrollToHighlight);
}

void StructureCanvas::setEnds(bool startIsNull, bool endIsNull)
{
    startIsNull_ = startIsNull;
    endIsNull_ = endIsNull;
    update();
}

QSize StructureCanvas::sizeHint() const
{
    return minimumSize();
}

int StructureCanvas::circleRadiusX(int n)
{
    return qMax(170, n * 42);
}

int StructureCanvas::circleRadiusY(int n)
{
    return qMax(95, n * 22);
}

// Return the rectangle of the highlighted node (empty if none).
// Used to scroll the view so a newly changed node is always visible.
QRect StructureCanvas::highlightedRect() const
{
    int n = static_cast<int>(nodes_.size());
    for (int i = 0; i < n; i++) {
        if (!nodes_[i].highlighted) continue;
        switch (layout_) {
        case Layout::Singly:
        case Layout::Doubly:
        case Layout::Queue: {
            int startX = MARGIN + (layout_ == Layout::Doubly ? 40 : 0);
            return QRect(startX + i * (NODE_W + GAP), MARGIN, NODE_W + GAP + 60, NODE_H + POINTER_SPACE + 20);
        }
        case Layout::Stack:
            return QRect(MARGIN, MARGIN + i * (NODE_H + 22), NODE_W + 120, NODE_H + POINTER_SPACE + 22);
        case Layout::Circular:
            return QRect();   // the whole circle is already sized to fit
        }
    }
    return QRect();
}

void StructureCanvas::scrollToHighlight()
{
    QRect r = highlightedRect();
    if (r.isNull()) return;
    // The canvas sits inside a QScrollArea: viewport -> scroll area.
    QWidget* viewport = parentWidget();
    auto* area = viewport ? qobject_cast<QScrollArea*>(viewport->parentWidget()) : nullptr;
    if (area) {
        area->ensureVisible(r.center().x(), r.center().y(), r.width() / 2 + 10, r.height() / 2 + 10);
    }
}

void StructureCanvas::updateSize()
{
    int n = static_cast<int>(nodes_.size());
    int w = 400, h = 200;
    if (n > 0) {
        switch (layout_) {
        case Layout::Singly:
        case Layout::Doubly:
        case Layout::Queue:
            w = MARGIN * 2 + n * NODE_W + n * GAP + 70;
            h = MARGIN * 2 + POINTER_SPACE + NODE_H + 20;
            break;
        case Layout::Stack:
            w = MARGIN * 2 + NODE_W + 160;
            h = MARGIN * 2 + POINTER_SPACE + n * (NODE_H + 22) + 30;
            break;
        case Layout::Circular: {
            // The circle is drawn as a flat ellipse so it fits in a short window.
            w = MARGIN * 2 + circleRadiusX(n) * 2 + CIRCLE_NODE_W + 40;
            h = MARGIN * 2 + circleRadiusY(n) * 2 + NODE_H + POINTER_SPACE + 50;
            break;
        }
        }
    }
    setMinimumSize(w, h);
    resize(qMax(w, width()), qMax(h, height()));
}

void StructureCanvas::drawArrow(QPainter& p, QPointF from, QPointF to, const QColor& color) const
{
    p.setPen(QPen(color, 2));
    p.drawLine(from, to);
    qreal angle = qAtan2(to.y() - from.y(), to.x() - from.x());
    QPointF a = to - QPointF(qCos(angle - 0.45) * 10, qSin(angle - 0.45) * 10);
    QPointF b = to - QPointF(qCos(angle + 0.45) * 10, qSin(angle + 0.45) * 10);
    QPainterPath head;
    head.moveTo(to);
    head.lineTo(a);
    head.lineTo(b);
    head.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawPath(head);
}

void StructureCanvas::drawPointers(QPainter& p, const QRectF& r, const QStringList& labels) const
{
    if (labels.isEmpty()) {
        return;
    }
    QString text = labels.join(" / ");
    QFont f = font();
    f.setPixelSize(12);
    f.setBold(true);
    p.setFont(f);
    QRectF box(r.center().x() - 60, r.top() - POINTER_SPACE + 2, 120, 18);
    p.setPen(Theme::Accent);
    p.drawText(box, Qt::AlignCenter, text);
    drawArrow(p, QPointF(r.center().x(), box.bottom() + 1), QPointF(r.center().x(), r.top() - 2),
              Theme::Accent);
}

void StructureCanvas::drawNode(QPainter& p, const QRectF& r, const VisualNode& node,
                               bool doublyFields, bool stackField) const
{
    // Body
    p.setPen(QPen(node.highlighted ? Theme::CardYellow : QColor("#3A3F45"),
                  node.highlighted ? 3 : 1.2));
    p.setBrush(node.highlighted ? QColor("#2E2A1C") : Theme::PanelRaised);
    p.drawRoundedRect(r, 10, 10);

    // Colour stripe on the left
    QRectF stripe(r.left() + 1, r.top() + 1, 7, r.height() - 2);
    p.setPen(Qt::NoPen);
    p.setBrush(node.color.isValid() ? node.color : Theme::TextMuted);
    p.drawRoundedRect(stripe, 3, 3);

    // Pointer field(s): "next" on the right, "prev" on the left for doubly
    p.setPen(QPen(QColor("#3A3F45"), 1));
    qreal fieldW = 18;
    p.drawLine(QPointF(r.right() - fieldW, r.top() + 6), QPointF(r.right() - fieldW, r.bottom() - 6));
    if (doublyFields) {
        p.drawLine(QPointF(r.left() + 8 + fieldW, r.top() + 6),
                   QPointF(r.left() + 8 + fieldW, r.bottom() - 6));
    }

    QRectF textRect = r.adjusted(14 + (doublyFields ? fieldW : 0), 6, -fieldW - 4, -6);
    QFont f = font();
    f.setPixelSize(13);
    f.setBold(true);
    p.setFont(f);
    p.setPen(Theme::Text);
    p.drawText(textRect.adjusted(0, 0, 0, -textRect.height() / 2), Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(node.title, Qt::ElideRight, int(textRect.width())));
    QFont small = font();
    small.setPixelSize(11);
    p.setFont(small);
    p.setPen(Theme::TextMuted);
    p.drawText(textRect.adjusted(0, textRect.height() / 2, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(node.detail, Qt::ElideRight, int(textRect.width())));

    Q_UNUSED(stackField);
}

void StructureCanvas::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#1B1E22"));

    int n = static_cast<int>(nodes_.size());
    QFont labelFont = font();
    labelFont.setPixelSize(12);
    labelFont.setBold(true);

    if (n == 0) {
        p.setPen(Theme::TextMuted);
        QFont f = font();
        f.setPixelSize(15);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, emptyText_);
        return;
    }

    QColor arrow("#8A9199");

    // ---------- Horizontal layouts ----------
    if (layout_ == Layout::Singly || layout_ == Layout::Doubly || layout_ == Layout::Queue) {
        bool doubly = layout_ == Layout::Doubly;
        qreal y = MARGIN + POINTER_SPACE;
        qreal x = MARGIN;
        if (doubly) {
            p.setFont(labelFont);
            p.setPen(Theme::TextMuted);
            p.drawText(QRectF(x - 6, y, 40, NODE_H), Qt::AlignCenter, startIsNull_ ? "NULL" : "...");
            x += 40;
        }
        for (int i = 0; i < n; i++) {
            QRectF r(x, y, NODE_W, NODE_H);
            drawNode(p, r, nodes_[i], doubly, false);
            drawPointers(p, r, nodes_[i].pointers);
            if (doubly && i == 0) {
                drawArrow(p, QPointF(r.left() + 16, r.center().y() + 12),
                          QPointF(r.left() - 12, r.center().y() + 12), arrow);   // prev = NULL
            }
            QPointF nextOut(r.right() - 9, r.center().y() - (doubly ? 10 : 0));
            if (i < n - 1) {
                QPointF nextIn(r.right() + GAP, nextOut.y());
                drawArrow(p, nextOut, nextIn, arrow);                            // next
                if (doubly) {
                    QPointF prevOut(r.right() + GAP + 16, r.center().y() + 12);
                    drawArrow(p, prevOut, QPointF(r.right() + 2, r.center().y() + 12),
                              QColor("#6E8FB8"));                                 // prev
                }
            } else {
                drawArrow(p, nextOut, QPointF(r.right() + 30, nextOut.y()), arrow);
                p.setFont(labelFont);
                p.setPen(Theme::TextMuted);
                p.drawText(QRectF(r.right() + 32, y, 50, NODE_H), Qt::AlignVCenter | Qt::AlignLeft,
                           endIsNull_ ? "NULL" : "...");
            }
            x += NODE_W + GAP;
        }
        return;
    }

    // ---------- Stack (vertical, top first) ----------
    if (layout_ == Layout::Stack) {
        qreal x = MARGIN + 60;
        qreal y = MARGIN + POINTER_SPACE;
        for (int i = 0; i < n; i++) {
            QRectF r(x, y, NODE_W, NODE_H);
            drawNode(p, r, nodes_[i], false, true);
            if (!nodes_[i].pointers.isEmpty()) {
                p.setFont(labelFont);
                p.setPen(Theme::Accent);
                p.drawText(QRectF(MARGIN - 10, r.top(), 56, NODE_H), Qt::AlignVCenter | Qt::AlignRight,
                           nodes_[i].pointers.join("/"));
                drawArrow(p, QPointF(MARGIN + 48, r.center().y()), QPointF(r.left() - 3, r.center().y()),
                          Theme::Accent);
            }
            QPointF out(r.center().x(), r.bottom());
            QPointF in(r.center().x(), r.bottom() + 20);
            drawArrow(p, out, in, arrow);
            if (i == n - 1) {
                p.setFont(labelFont);
                p.setPen(Theme::TextMuted);
                p.drawText(QRectF(r.left(), r.bottom() + 20, NODE_W, 20), Qt::AlignCenter, "NULL");
            }
            y += NODE_H + 22;
        }
        return;
    }

    // ---------- Circular ----------
    int radiusX = circleRadiusX(n);
    int radiusY = circleRadiusY(n);
    QPointF center(width() / 2.0, height() / 2.0 + 20);
    std::vector<QRectF> rects;
    for (int i = 0; i < n; i++) {
        qreal angle = -M_PI / 2 + (2 * M_PI * i) / n;
        QPointF c(center.x() + radiusX * qCos(angle), center.y() + radiusY * qSin(angle));
        rects.push_back(QRectF(c.x() - CIRCLE_NODE_W / 2.0, c.y() - NODE_H / 2.0, CIRCLE_NODE_W, NODE_H));
    }
    for (int i = 0; i < n; i++) {
        QRectF a = rects[i];
        QRectF b = rects[(i + 1) % n];
        if (n == 1) {
            // Single node: its next pointer points to itself.
            p.setPen(QPen(arrow, 2));
            p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(a.right() - 20, a.top() - 30, 50, 50), -90 * 16, 270 * 16);
            continue;
        }
        // Arrow from the edge of a toward the edge of b
        QPointF ca = a.center(), cb = b.center();
        QPointF dir = cb - ca;
        qreal len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
        QPointF unit = dir / len;
        qreal shrinkA = qMin(CIRCLE_NODE_W / 2.0 / qMax(0.01, qAbs(unit.x())), NODE_H / 2.0 / qMax(0.01, qAbs(unit.y())));
        drawArrow(p, ca + unit * (shrinkA + 2), cb - unit * (shrinkA + 6),
                  (i == n - 1) ? Theme::AccentEmerald : arrow);   // tail -> head in green
    }
    for (int i = 0; i < n; i++) {
        drawNode(p, rects[i], nodes_[i], false, false);
        drawPointers(p, rects[i], nodes_[i].pointers);
    }
    p.setFont(labelFont);
    p.setPen(Theme::TextMuted);
    p.drawText(QRectF(16, 10, 260, 40), Qt::AlignLeft | Qt::AlignTop,
               clockwise_ ? QString::fromUtf8("↻ clockwise\nnext = node->next")
                          : QString::fromUtf8("↺ counter-clockwise\nnext = predecessor(node)"));
}
