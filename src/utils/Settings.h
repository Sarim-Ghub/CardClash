// Settings.h
// User preferences, saved as a JSON file in the user's app-data folder
// (on Windows: C:/Users/<name>/AppData/Roaming/CardClash/settings.json).

#ifndef CARDCLASH_SETTINGS_H
#define CARDCLASH_SETTINGS_H

#include <QString>

struct AppSettings {
    QString profileName = "Player";
    int turnSeconds = 30;          // 0 = no turn timer
    bool stackingEnabled = false;  // optional +2 / +4 stacking rule
    int computerLevel = 1;         // 0 = Easy, 1 = Normal
    bool soundEnabled = true;
    int volume = 70;               // 0..100
    bool animationsEnabled = true;
    bool reducedMotion = false;    // shorter / fewer animations
    bool showPlayableHints = true; // dim cards that cannot be played
    bool startFullScreen = false;

    static QString filePath();
    static AppSettings load();     // defaults if the file is missing or broken
    bool save() const;
};

#endif
