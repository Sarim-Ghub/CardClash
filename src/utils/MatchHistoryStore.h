// MatchHistoryStore.h
// Saves finished (or abandoned) matches as JSON files and loads them again
// for the Match History screen and the replay viewer.
// Folder: <AppData>/CardClash/matches/

#ifndef CARDCLASH_MATCHHISTORYSTORE_H
#define CARDCLASH_MATCHHISTORYSTORE_H

#include <QList>
#include <QSet>
#include <QString>
#include <vector>

#include "../engine/GameEngine.h"

struct SavedPlayer {
    int id = -1;
    QString name;
    int score = 0;
    int cardsLeft = 0;
    bool isComputer = false;
};

struct SavedMatch {
    QString fileName;          // file the match was loaded from
    QString savedAt;           // ISO date/time
    QString result;            // "Finished" or "Abandoned"
    QString winnerName;        // empty if nobody won
    QList<SavedPlayer> players;
    int totalTurns = 0;
    int cardsPlayed = 0;
    int cardsDrawn = 0;
    long long durationSeconds = 0;
    std::vector<MoveRecord> moves;   // in order, used to rebuild the history list
};

class MatchHistoryStore {
public:
    static QString folder();
    // Writes the engine's match to a new JSON file. Returns the file path or "".
    static QString save(const GameEngine& engine, const QSet<int>& computerIds,
                        const QString& folderPath = QString());
    static QList<SavedMatch> loadAll(const QString& folderPath = QString());  // newest first
    static bool load(const QString& filePath, SavedMatch& out);
    static bool remove(const QString& filePath);
};

#endif
