// StructureVisuals.cpp

#include "StructureVisuals.h"

#include "Theme.h"

namespace StructureVisuals {

namespace {
bool touched(const OperationInfo& op, int id)
{
    return op.success && op.highlightedId >= 0 && op.highlightedId == id;
}

QString cardTitle(const Card& c)
{
    return QString::fromStdString(c.toString());
}
}

std::vector<VisualNode> hand(const SinglyLinkedList& list)
{
    std::vector<VisualNode> nodes;
    for (const CardNode* n = list.head(); n != nullptr; n = n->next) {
        VisualNode v;
        v.title = cardTitle(n->card);
        v.detail = "id " + QString::number(n->card.id) + "  ·  " + QString::number(n->card.points()) + " pts";
        v.color = Theme::cardColor(n->card.isWild() ? CardColor::Wild : n->card.color);
        if (n->card.isWild()) {
            v.color = Theme::Accent;
        }
        v.highlighted = touched(list.lastOperation(), n->card.id);
        if (n == list.head()) v.pointers << "head";
        if (n == list.tail()) v.pointers << "tail";
        nodes.push_back(v);
    }
    return nodes;
}

std::vector<VisualNode> history(const DoublyLinkedList& list, bool showCursor)
{
    std::vector<VisualNode> nodes;
    for (const HistoryNode* n = list.head(); n != nullptr; n = n->next) {
        const MoveRecord& r = n->record;
        VisualNode v;
        v.title = "#" + QString::number(r.moveId) + " " + QString::fromStdString(r.action);
        v.detail = QString::fromStdString(r.playerName);
        if (!r.cardInfo.empty()) {
            v.detail += " · " + QString::fromStdString(r.cardInfo);
        }
        v.color = r.action == "PLAY" ? Theme::AccentEmerald
                : r.action == "DRAW" || r.action == "PENALTY" ? Theme::CardYellow
                : r.action == "WIN" ? Theme::Accent : Theme::TextMuted;
        v.highlighted = touched(list.lastOperation(), r.moveId);
        if (n == list.head()) v.pointers << "head";
        if (n == list.tail()) v.pointers << "tail";
        if (showCursor && n == list.replayCursor()) v.pointers << "cursor";
        nodes.push_back(v);
    }
    return nodes;
}

std::vector<VisualNode> players(const CircularLinkedList& list)
{
    std::vector<VisualNode> nodes;
    const PlayerNode* n = list.head();
    for (int i = 0; i < list.size(); i++) {       // bounded: never loops forever
        VisualNode v;
        v.title = QString::fromStdString(n->player.name);
        v.detail = "id " + QString::number(n->player.id) + " · " + QString::number(n->hand->count())
                   + " cards · " + QString::number(n->player.score) + " pts";
        if (n->player.status == PlayerStatus::Disconnected) {
            v.detail += " · offline";
        }
        v.color = n->player.isComputer ? QColor("#5C7A99") : Theme::Accent;
        v.highlighted = touched(list.lastOperation(), n->player.id);
        if (n == list.head()) v.pointers << "head";
        if (n == list.tail()) v.pointers << "tail";
        if (n == list.getCurrent()) v.pointers << "current";
        nodes.push_back(v);
        n = n->next;
    }
    return nodes;
}

std::vector<VisualNode> stack(const CardStack& s, bool faceDown)
{
    std::vector<VisualNode> nodes;
    for (const StackNode* n = s.top(); n != nullptr; n = n->below) {
        VisualNode v;
        if (faceDown) {
            v.title = "(hidden card)";
            v.detail = "face down";
            v.color = Theme::CardBack.lighter(160);
        } else {
            v.title = cardTitle(n->card);
            v.detail = "id " + QString::number(n->card.id);
            v.color = Theme::cardColor(n->card.color);
            v.highlighted = touched(s.lastOperation(), n->card.id);
        }
        if (n == s.top()) v.pointers << "top";
        nodes.push_back(v);
    }
    return nodes;
}

std::vector<VisualNode> queue(const PlayerQueue& q)
{
    std::vector<VisualNode> nodes;
    for (const QueueNode* n = q.frontNode(); n != nullptr; n = n->next) {
        VisualNode v;
        v.title = QString::fromStdString(n->data.name);
        v.detail = "id " + QString::number(n->data.playerId) + " · room "
                   + QString::fromStdString(n->data.roomCode);
        v.color = Theme::AccentEmerald;
        v.highlighted = touched(q.lastOperation(), n->data.playerId);
        if (n == q.frontNode()) v.pointers << "front";
        if (n == q.rearNode()) v.pointers << "rear";
        nodes.push_back(v);
    }
    return nodes;
}

QString describe(const OperationInfo& op)
{
    QString text = QString::fromStdString(op.name) + "  ·  " + QString::fromStdString(op.complexity);
    if (op.highlightedId >= 0) {
        text += "  ·  node " + QString::number(op.highlightedId);
    }
    text += op.success ? "  ·  ok" : "  ·  rejected";
    return text;
}

}
