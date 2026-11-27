// Protocol.cpp

#include "Protocol.h"

#include <QJsonDocument>
#include <QRandomGenerator>

namespace Protocol {

QByteArray encode(const QJsonObject& message)
{
    return QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n';
}

bool takeMessages(QByteArray& buffer, QList<QJsonObject>& out, int& badLines)
{
    int newline = buffer.indexOf('\n');
    while (newline != -1) {
        QByteArray line = buffer.left(newline);
        buffer.remove(0, newline + 1);
        if (!line.trimmed().isEmpty()) {
            QJsonParseError error;
            QJsonDocument doc = QJsonDocument::fromJson(line, &error);
            if (error.error == QJsonParseError::NoError && doc.isObject()) {
                out.append(doc.object());
            } else {
                badLines++;
            }
        }
        newline = buffer.indexOf('\n');
    }
    return buffer.size() <= MAX_LINE_BYTES;
}

QString cleanName(const QString& name, QString& error)
{
    QString trimmed = name.simplified();
    if (trimmed.isEmpty()) {
        error = "Please enter a name.";
        return QString();
    }
    if (trimmed.size() > 16) {
        error = "Names can have at most 16 characters.";
        return QString();
    }
    for (QChar c : trimmed) {
        if (QString(";|:[],?").contains(c) || !c.isPrint()) {
            error = "Names cannot contain ; | : [ ] , or ?";
            return QString();
        }
    }
    return trimmed;
}

QString makeRoomCode()
{
    const QString letters = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    QString code;
    for (int i = 0; i < 6; i++) {
        code += letters[QRandomGenerator::global()->bounded(letters.size())];
    }
    return code;
}

// ---------------------------------------------------------------------

QJsonObject cardToJson(const Card& card)
{
    return QJsonObject{{"id", card.id},
                       {"c", static_cast<int>(card.color)},
                       {"t", static_cast<int>(card.type)},
                       {"n", card.number}};
}

bool cardFromJson(const QJsonObject& json, Card& out)
{
    int color = json.value("c").toInt(-1);
    int type = json.value("t").toInt(-1);
    if (color < 0 || color > static_cast<int>(CardColor::Wild)
        || type < 0 || type > static_cast<int>(CardType::WildDrawFour)) {
        return false;
    }
    out = Card(json.value("id").toInt(-1), static_cast<CardColor>(color),
               static_cast<CardType>(type), json.value("n").toInt(-1));
    return out.isValid() && out.id <= 107;          // real deck ids only
}

QJsonObject moveToJson(const MoveRecord& move)
{
    return QJsonObject{{"id", move.moveId},
                       {"p", move.playerId},
                       {"name", QString::fromStdString(move.playerName)},
                       {"a", QString::fromStdString(move.action)},
                       {"card", QString::fromStdString(move.cardInfo)},
                       {"time", static_cast<double>(move.timestamp)},
                       {"state", QString::fromStdString(move.stateSnapshot)},
                       {"note", QString::fromStdString(move.note)}};
}

bool moveFromJson(const QJsonObject& json, MoveRecord& out)
{
    out.moveId = json.value("id").toInt(0);
    out.playerId = json.value("p").toInt(-1);
    out.playerName = json.value("name").toString().toStdString();
    out.action = json.value("a").toString().toStdString();
    out.cardInfo = json.value("card").toString().toStdString();
    out.timestamp = static_cast<long long>(json.value("time").toDouble());
    out.stateSnapshot = json.value("state").toString().toStdString();
    out.note = json.value("note").toString().toStdString();
    return out.moveId > 0 && !out.action.empty();
}

QJsonObject viewToJson(const TableView& view)
{
    QJsonArray players;
    for (const PlayerView& p : view.players) {
        QJsonArray hand;
        for (const Card& c : p.hand) {
            hand.append(cardToJson(c));
        }
        players.append(QJsonObject{{"id", p.id},
                                   {"name", QString::fromStdString(p.name)},
                                   {"cpu", p.isComputer},
                                   {"on", p.connected},
                                   {"score", p.score},
                                   {"count", p.handCount},
                                   {"visible", p.handVisible},
                                   {"hand", hand}});
    }
    QJsonArray discard;
    for (const Card& c : view.discard) {
        discard.append(cardToJson(c));
    }
    QJsonArray history;
    for (const MoveRecord& m : view.newHistory) {
        history.append(moveToJson(m));
    }
    return QJsonObject{{"viewer", view.viewerId},
                       {"phase", view.phase},
                       {"players", players},
                       {"current", view.currentPlayerId},
                       {"cw", view.clockwise},
                       {"discard", discard},
                       {"draw", view.drawCount},
                       {"color", view.activeColor},
                       {"pending", view.pendingDraw},
                       {"drawn", view.drawnCardId},
                       {"clash", view.clashPendingId},
                       {"winner", view.winnerId},
                       {"stacking", view.stacking},
                       {"start", static_cast<double>(view.startTimeMs)},
                       {"end", static_cast<double>(view.endTimeMs)},
                       {"turns", view.totalTurns},
                       {"played", view.cardsPlayed},
                       {"drawnTotal", view.cardsDrawn},
                       {"historyReset", view.historyReset},
                       {"history", history}};
}

bool viewFromJson(const QJsonObject& json, TableView& out)
{
    out = TableView();
    out.viewerId = json.value("viewer").toInt(-1);
    out.phase = json.value("phase").toInt(-1);
    if (out.phase < 0 || out.phase > 2) {
        return false;
    }
    QJsonArray players = json.value("players").toArray();
    if (players.size() < 2 || players.size() > 4) {
        return false;
    }
    for (const QJsonValue& value : players) {
        QJsonObject o = value.toObject();
        PlayerView p;
        p.id = o.value("id").toInt(-1);
        p.name = o.value("name").toString().toStdString();
        p.isComputer = o.value("cpu").toBool();
        p.connected = o.value("on").toBool(true);
        p.score = o.value("score").toInt(0);
        p.handCount = o.value("count").toInt(-1);
        p.handVisible = o.value("visible").toBool();
        if (p.id < 0 || p.name.empty() || p.handCount < 0 || p.handCount > 108 || p.score < 0) {
            return false;
        }
        for (const QJsonValue& c : o.value("hand").toArray()) {
            Card card;
            if (!cardFromJson(c.toObject(), card)) {
                return false;
            }
            p.hand.push_back(card);
        }
        if (p.handVisible && static_cast<int>(p.hand.size()) != p.handCount) {
            return false;
        }
        out.players.push_back(p);
    }
    out.currentPlayerId = json.value("current").toInt(-1);
    out.clockwise = json.value("cw").toBool(true);
    for (const QJsonValue& c : json.value("discard").toArray()) {
        Card card;
        if (!cardFromJson(c.toObject(), card)) {
            return false;
        }
        out.discard.push_back(card);
    }
    out.drawCount = json.value("draw").toInt(-1);
    out.activeColor = json.value("color").toInt(-1);
    if (out.drawCount < 0 || out.drawCount > 108 || out.activeColor < 0 || out.activeColor > 4) {
        return false;
    }
    out.pendingDraw = json.value("pending").toInt(0);
    out.drawnCardId = json.value("drawn").toInt(-1);
    out.clashPendingId = json.value("clash").toInt(-1);
    out.winnerId = json.value("winner").toInt(-1);
    out.stacking = json.value("stacking").toBool();
    out.startTimeMs = static_cast<long long>(json.value("start").toDouble());
    out.endTimeMs = static_cast<long long>(json.value("end").toDouble());
    out.totalTurns = json.value("turns").toInt(0);
    out.cardsPlayed = json.value("played").toInt(0);
    out.cardsDrawn = json.value("drawnTotal").toInt(0);
    out.historyReset = json.value("historyReset").toBool();
    for (const QJsonValue& m : json.value("history").toArray()) {
        MoveRecord move;
        if (!moveFromJson(m.toObject(), move)) {
            return false;
        }
        out.newHistory.push_back(move);
    }
    return true;
}

}
