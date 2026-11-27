// SettingsPage.h
// Sound, animation, reduced motion, profile and display preferences.
// Saved to settings.json when the user presses Save.

#ifndef CARDCLASH_SETTINGSPAGE_H
#define CARDCLASH_SETTINGSPAGE_H

#include <QWidget>

#include "../utils/Settings.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QSlider;

class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget* parent = nullptr);
    void load(const AppSettings& settings);

signals:
    void saved(const AppSettings& settings);
    void backClicked();

private:
    QLineEdit* profileName_;
    QCheckBox* sound_;
    QSlider* volume_;
    QCheckBox* animations_;
    QCheckBox* reducedMotion_;
    QComboBox* turnTimer_;
    QCheckBox* stacking_;
    QComboBox* computerLevel_;
    QCheckBox* hints_;
    QCheckBox* fullScreen_;
    QLabel* status_;

    void onSave();
};

#endif
