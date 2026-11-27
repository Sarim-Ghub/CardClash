// MainMenuPage.h
// First screen: CardClash logo and the main navigation buttons.

#ifndef CARDCLASH_MAINMENUPAGE_H
#define CARDCLASH_MAINMENUPAGE_H

#include <QWidget>

class MainMenuPage : public QWidget {
    Q_OBJECT

public:
    explicit MainMenuPage(QWidget* parent = nullptr);

signals:
    void playNowClicked();
    void localMultiplayerClicked();
    void createRoomClicked();
    void joinRoomClicked();
    void bluetoothClicked();
    void howToPlayClicked();
    void matchHistoryClicked();
    void inspectorDemoClicked();
    void sandboxClicked();
    void settingsClicked();
    void quitClicked();
};

// The logo: three fanned cards painted next to the word "CardClash".
class LogoWidget : public QWidget {
public:
    explicit LogoWidget(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
};

#endif
