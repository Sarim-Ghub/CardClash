// HandoverPage.h
// Private handover screen for local multiplayer. It covers the table so the
// next player's cards are not shown until that player is holding the device.
// It also gives the previous player a last chance to call CLASH.

#ifndef CARDCLASH_HANDOVERPAGE_H
#define CARDCLASH_HANDOVERPAGE_H

#include <QWidget>

class QLabel;
class QPushButton;

class HandoverPage : public QWidget {
    Q_OBJECT

public:
    explicit HandoverPage(QWidget* parent = nullptr);

    // clashPlayerId = -1 when nobody needs to call CLASH.
    void prepare(const QString& nextPlayer, int clashPlayerId, const QString& clashPlayerName);

signals:
    void readyClicked();
    void clashClicked(int playerId);

private:
    QLabel* title_;
    QLabel* hint_;
    QPushButton* clashButton_;
    int clashPlayerId_;
};

#endif
