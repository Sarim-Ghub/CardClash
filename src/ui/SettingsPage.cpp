// SettingsPage.cpp

#include "SettingsPage.h"
#include "SoundPlayer.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget* parent) : QWidget(parent)
{
    // The settings card sits inside a scroll area. On a small screen (or with
    // Windows display scaling) the page can then scroll instead of squeezing
    // the rows on top of each other.
    auto* pageLayout = new QVBoxLayout(this);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    auto* content = new QWidget;
    content->setObjectName("row");               // transparent background
    scroll->setWidget(content);
    pageLayout->addWidget(scroll);

    auto* outer = new QVBoxLayout(content);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(560);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(10);

    auto* title = new QLabel("Settings");
    title->setObjectName("title");
    layout->addWidget(title);

    auto section = [&](const QString& text) {
        auto* label = new QLabel(text);
        label->setObjectName("sectionTitle");
        layout->addSpacing(6);
        layout->addWidget(label);
    };

    section("Profile");
    auto* profileForm = new QFormLayout;
    profileName_ = new QLineEdit;
    profileName_->setMaxLength(16);
    profileForm->addRow("Your name", profileName_);
    layout->addLayout(profileForm);

    section("Sound");
    sound_ = new QCheckBox("Sound effects");
    volume_ = new QSlider(Qt::Horizontal);
    volume_->setRange(0, 100);
    auto* volumeRow = new QHBoxLayout;
    volumeRow->addWidget(new QLabel("Volume"));
    volumeRow->addWidget(volume_, 1);
    layout->addWidget(sound_);
    layout->addLayout(volumeRow);
    connect(sound_, &QCheckBox::toggled, volume_, &QSlider::setEnabled);
    if (!SoundPlayer::isAvailable()) {
        sound_->setText("Sound effects (not available: built without Qt Multimedia)");
        sound_->setEnabled(false);
    }

    section("Motion");
    animations_ = new QCheckBox("Card animations");
    reducedMotion_ = new QCheckBox("Reduced motion (shorter animations, faster computer turns)");
    layout->addWidget(animations_);
    layout->addWidget(reducedMotion_);

    section("Game");
    auto* gameForm = new QFormLayout;
    turnTimer_ = new QComboBox;
    turnTimer_->addItem("Off", 0);
    turnTimer_->addItem("15 seconds", 15);
    turnTimer_->addItem("30 seconds", 30);
    turnTimer_->addItem("45 seconds", 45);
    turnTimer_->addItem("60 seconds", 60);
    gameForm->addRow("Turn timer", turnTimer_);
    computerLevel_ = new QComboBox;
    computerLevel_->addItem("Easy  (plays the first card that fits)", 0);
    computerLevel_->addItem("Normal  (keeps wilds, attacks the leader)", 1);
    gameForm->addRow("Computer players", computerLevel_);
    layout->addLayout(gameForm);
    stacking_ = new QCheckBox("Allow stacking (+2 on +2, +4 on +4)");
    layout->addWidget(stacking_);

    section("Display");
    hints_ = new QCheckBox("Dim cards that cannot be played");
    fullScreen_ = new QCheckBox("Start in full screen");
    layout->addWidget(hints_);
    layout->addWidget(fullScreen_);

    status_ = new QLabel;
    status_->setObjectName("muted");
    layout->addWidget(status_);

    auto* buttons = new QHBoxLayout;
    auto* back = new QPushButton("Back");
    auto* save = new QPushButton("Save");
    save->setObjectName("primary");
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(save);
    layout->addLayout(buttons);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(back, &QPushButton::clicked, this, &SettingsPage::backClicked);
    connect(save, &QPushButton::clicked, this, &SettingsPage::onSave);
}

void SettingsPage::load(const AppSettings& s)
{
    profileName_->setText(s.profileName);
    sound_->setChecked(s.soundEnabled);
    volume_->setValue(s.volume);
    volume_->setEnabled(s.soundEnabled);
    animations_->setChecked(s.animationsEnabled);
    reducedMotion_->setChecked(s.reducedMotion);
    int index = turnTimer_->findData(s.turnSeconds);
    turnTimer_->setCurrentIndex(index >= 0 ? index : 2);
    stacking_->setChecked(s.stackingEnabled);
    computerLevel_->setCurrentIndex(qBound(0, s.computerLevel, 1));
    hints_->setChecked(s.showPlayableHints);
    fullScreen_->setChecked(s.startFullScreen);
    status_->clear();
}

void SettingsPage::onSave()
{
    QString name = profileName_->text().trimmed();
    if (name.isEmpty()) {
        status_->setObjectName("error");
        status_->setStyleSheet("color: #FF8A8E;");
        status_->setText("Your name cannot be empty.");
        return;
    }
    AppSettings s;
    s.profileName = name;
    s.soundEnabled = sound_->isChecked();
    s.volume = volume_->value();
    s.animationsEnabled = animations_->isChecked();
    s.reducedMotion = reducedMotion_->isChecked();
    s.turnSeconds = turnTimer_->currentData().toInt();
    s.stackingEnabled = stacking_->isChecked();
    s.computerLevel = computerLevel_->currentData().toInt();
    s.showPlayableHints = hints_->isChecked();
    s.startFullScreen = fullScreen_->isChecked();

    status_->setStyleSheet("");
    if (s.save()) {
        status_->setText("Saved. Rule changes apply from the next match.");
    } else {
        status_->setStyleSheet("color: #FF8A8E;");
        status_->setText("Could not write the settings file. Changes apply for this session only.");
    }
    emit saved(s);
}
