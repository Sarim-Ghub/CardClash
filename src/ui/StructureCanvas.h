// StructureCanvas.h
// Draws linked structures as boxes and arrows: singly, doubly and circular
// linked lists, a stack and a queue. The Inspector and the Sandbox fill it
// with one VisualNode per REAL node, collected by walking the real pointers.

#ifndef CARDCLASH_STRUCTURECANVAS_H
#define CARDCLASH_STRUCTURECANVAS_H

#include <QColor>
#include <QStringList>
#include <QWidget>
#include <vector>

struct VisualNode {
    QString title;            // main text, e.g. "Red 7"
    QString detail;           // small text, e.g. "id 14"
    QColor color;             // stripe colour (card colour, player colour...)
    bool highlighted = false; // node touched by the last operation
    QStringList pointers;     // labels pointing at this node: "head", "tail", "current"
};

class StructureCanvas : public QWidget {
public:
    enum class Layout {
        Singly,     // head -> a -> b -> NULL
        Doubly,     // NULL <- a <-> b -> NULL
        Circular,   // a -> b -> c -> back to a
        Stack,      // vertical, top first
        Queue       // front -> a -> b <- rear
    };

    explicit StructureCanvas(QWidget* parent = nullptr);

    void setStructure(Layout layout, const std::vector<VisualNode>& nodes,
                      const QString& emptyText, bool clockwise = true);
    QSize sizeHint() const override;
    // For a partial view (replay window): show "..." instead of NULL when
    // the list continues beyond the first / last drawn node.
    void setEnds(bool startIsNull, bool endIsNull);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    Layout layout_;
    std::vector<VisualNode> nodes_;
    QString emptyText_;
    bool clockwise_;
    bool startIsNull_ = true;
    bool endIsNull_ = true;

    static const int NODE_W = 128;
    static const int CIRCLE_NODE_W = 172;   // player nodes need more text room
    static const int NODE_H = 66;
    static const int GAP = 46;
    static const int MARGIN = 30;
    static const int POINTER_SPACE = 40;

    void updateSize();
    void scrollToHighlight();
    QRect highlightedRect() const;
    static int circleRadiusX(int n);
    static int circleRadiusY(int n);
    void drawNode(QPainter& p, const QRectF& r, const VisualNode& node, bool doublyFields,
                  bool stackField) const;
    void drawArrow(QPainter& p, QPointF from, QPointF to, const QColor& color) const;
    void drawPointers(QPainter& p, const QRectF& r, const QStringList& labels) const;
};

#endif
