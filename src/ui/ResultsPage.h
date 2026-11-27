// ResultsPage.h
// Winner announcement, scoreboard and match statistics.

#ifndef CARDCLASH_RESULTSPAGE_H
#define CARDCLASH_RESULTSPAGE_H

#include <QWidget>

#include "../controllers/GameController.h"

class QLabel;
class QTableWidget;

class ResultsPage : public QWidget {
    Q_OBJECT

public:
    explicit ResultsPage(QWidget* parent = nullptr);
    void showResults(const GameController& controller);

signals:
    void rematchClicked();
    void menuClicked();
    void replayClicked();

private:
    QLabel* winner_;
    QLabel* subtitle_;
    QTableWidget* scoreboard_;
    QLabel* turns_;
    QLabel* played_;
    QLabel* drawn_;
    QLabel* duration_;
};

#endif
