// MatchHistoryStore.cpp

#include "MatchHistoryStore.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

QString MatchHistoryStore::folder()
{
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/matches";
    QDir().mkpath(path);
    return path;
}

QString MatchHistoryStore::save(const GameEngine& engine, const QSet<int>& computerIds,
                                const QString& folderPath)
{
    QString dir = folderPath.isEmpty() ? folder() : folderPath;
    QDir().mkpath(dir);

    QJsonObject root;
    root["version"] = 1;
    QDateTime now = QDateTime::currentDateTime();
    root["savedAt"] = now.toString(Qt::ISODate);
    bool finished = engine.phase() == GamePhase::Finished && engine.winnerId() >= 0;
    root["result"] = finished ? "Finished" : "Abandoned";

    QJsonArray players;
    QString winnerName;
    for (const Player& p : engine.players().toVector()) {
        QJsonObject o;
        o["id"] = p.id;
        o["name"] = QString::fromStdString(p.name);
        o["score"] = p.score;
        o["cardsLeft"] = engine.handCount(p.id);
        o["isComputer"] = computerIds.contains(p.id);
        players.append(o);
        if (p.id == engine.winnerId()) {
            winnerName = QString::fromStdString(p.name);
        }
    }
    root["players"] = players;
    root["winner"] = winnerName;

    const MatchStats& s = engine.stats();
    QJsonObject stats;
    stats["totalTurns"] = s.totalTurns;
    stats["cardsPlayed"] = s.cardsPlayed;
    stats["cardsDrawn"] = s.cardsDrawn;
    long long end = s.endTimeMs > 0 ? s.endTimeMs : now.toMSecsSinceEpoch();
    stats["durationSeconds"] = static_cast<double>(end > s.startTimeMs ? (end - s.startTimeMs) / 1000 : 0);
    root["stats"] = stats;

    // Walk the doubly linked list from head to tail.
    QJsonArray moves;
    for (const HistoryNode* n = engine.history().head(); n != nullptr; n = n->next) {
        const MoveRecord& r = n->record;
        QJsonObject m;
        m["moveId"] = r.moveId;
        m["playerId"] = r.playerId;
        m["playerName"] = QString::fromStdString(r.playerName);
        m["action"] = QString::fromStdString(r.action);
        m["cardInfo"] = QString::fromStdString(r.cardInfo);
        m["timestamp"] = static_cast<double>(r.timestamp);
        m["state"] = QString::fromStdString(r.stateSnapshot);
        m["note"] = QString::fromStdString(r.note);
        moves.append(m);
    }
    root["moves"] = moves;

    // Two matches can be saved in the same millisecond (e.g. leaving right after
    // a finished match), so add _1, _2, ... instead of overwriting a file.
    QString base = dir + "/match_" + now.toString("yyyyMMdd_HHmmss_zzz");
    QString path = base + ".json";
    for (int n = 1; QFile::exists(path); n++) {
        path = base + "_" + QString::number(n) + ".json";
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return QString();
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return path;
}

bool MatchHistoryStore::load(const QString& filePath, SavedMatch& out)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return false;                       // damaged file is skipped
    }
    QJsonObject root = doc.object();
    out = SavedMatch();
    out.fileName = filePath;
    out.savedAt = root["savedAt"].toString();
    out.result = root["result"].toString("Finished");
    out.winnerName = root["winner"].toString();
    for (const QJsonValue& v : root["players"].toArray()) {
        QJsonObject o = v.toObject();
        SavedPlayer p;
        p.id = o["id"].toInt();
        p.name = o["name"].toString();
        p.score = o["score"].toInt();
        p.cardsLeft = o["cardsLeft"].toInt();
        p.isComputer = o["isComputer"].toBool();
        out.players.append(p);
    }
    QJsonObject stats = root["stats"].toObject();
    out.totalTurns = stats["totalTurns"].toInt();
    out.cardsPlayed = stats["cardsPlayed"].toInt();
    out.cardsDrawn = stats["cardsDrawn"].toInt();
    out.durationSeconds = static_cast<long long>(stats["durationSeconds"].toDouble());
    for (const QJsonValue& v : root["moves"].toArray()) {
        QJsonObject m = v.toObject();
        MoveRecord r;
        r.moveId = m["moveId"].toInt();
        r.playerId = m["playerId"].toInt();
        r.playerName = m["playerName"].toString().toStdString();
        r.action = m["action"].toString().toStdString();
        r.cardInfo = m["cardInfo"].toString().toStdString();
        r.timestamp = static_cast<long long>(m["timestamp"].toDouble());
        r.stateSnapshot = m["state"].toString().toStdString();
        r.note = m["note"].toString().toStdString();
        out.moves.push_back(r);
    }
    return !out.players.isEmpty();
}

QList<SavedMatch> MatchHistoryStore::loadAll(const QString& folderPath)
{
    QDir dir(folderPath.isEmpty() ? folder() : folderPath);
    QList<SavedMatch> matches;
    QStringList files = dir.entryList({"match_*.json"}, QDir::Files, QDir::Name | QDir::Reversed);
    for (const QString& name : files) {
        SavedMatch m;
        if (load(dir.filePath(name), m)) {
            matches.append(m);
        }
    }
    return matches;
}

bool MatchHistoryStore::remove(const QString& filePath)
{
    return QFile::remove(filePath);
}
