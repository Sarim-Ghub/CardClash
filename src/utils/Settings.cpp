// Settings.cpp

#include "Settings.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

QString AppSettings::filePath()
{
    QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(folder);
    return folder + "/settings.json";
}

AppSettings AppSettings::load()
{
    AppSettings s;
    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly)) {
        return s;                                  // first run: defaults
    }
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) {
        return s;                                  // damaged file: defaults
    }
    QJsonObject o = doc.object();
    s.profileName = o.value("profileName").toString(s.profileName).trimmed();
    if (s.profileName.isEmpty()) {
        s.profileName = "Player";
    }
    s.turnSeconds = qBound(0, o.value("turnSeconds").toInt(s.turnSeconds), 120);
    s.stackingEnabled = o.value("stackingEnabled").toBool(s.stackingEnabled);
    s.computerLevel = qBound(0, o.value("computerLevel").toInt(s.computerLevel), 1);
    s.soundEnabled = o.value("soundEnabled").toBool(s.soundEnabled);
    s.volume = qBound(0, o.value("volume").toInt(s.volume), 100);
    s.animationsEnabled = o.value("animationsEnabled").toBool(s.animationsEnabled);
    s.reducedMotion = o.value("reducedMotion").toBool(s.reducedMotion);
    s.showPlayableHints = o.value("showPlayableHints").toBool(s.showPlayableHints);
    s.startFullScreen = o.value("startFullScreen").toBool(s.startFullScreen);
    return s;
}

bool AppSettings::save() const
{
    QJsonObject o;
    o["profileName"] = profileName;
    o["turnSeconds"] = turnSeconds;
    o["stackingEnabled"] = stackingEnabled;
    o["computerLevel"] = computerLevel;
    o["soundEnabled"] = soundEnabled;
    o["volume"] = volume;
    o["animationsEnabled"] = animationsEnabled;
    o["reducedMotion"] = reducedMotion;
    o["showPlayableHints"] = showPlayableHints;
    o["startFullScreen"] = startFullScreen;

    QFile file(filePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    return true;
}
