// SetupPage.h
// Local match setup: number of players, their names, and whether each seat
// is a human or a computer player.

#ifndef CARDCLASH_SETUPPAGE_H
#define CARDCLASH_SETUPPAGE_H

#include <QWidget>

#include "../controllers/GameController.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QSpinBox;

class SetupPage : public QWidget {
    Q_OBJECT

public:
    explicit SetupPage(QWidget* parent = nullptr);

    // Fills the form with sensible defaults (first seat = profile name).
    void prepare(const QString& profileName, bool allHumans);
    void showError(const QString& message);

signals:
    void startRequested(const QList<SeatConfig>& seats);
    void backClicked();

private:
    QSpinBox* playerCount_;
    QLineEdit* names_[4];
    QComboBox* types_[4];
    QWidget* rows_[4];
    QLabel* error_;

    void updateRows();
    void onStart();
};

#endif
