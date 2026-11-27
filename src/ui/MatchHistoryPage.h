// MatchHistoryPage.h
// Lists saved matches (JSON files) with their result and statistics, and
// opens the replay viewer for the selected one.

#ifndef CARDCLASH_MATCHHISTORYPAGE_H
#define CARDCLASH_MATCHHISTORYPAGE_H

#include <QWidget>

#include "../utils/MatchHistoryStore.h"

class QLabel;
class QListWidget;
class QPushButton;

class MatchHistoryPage : public QWidget {
    Q_OBJECT

public:
    explicit MatchHistoryPage(QWidget* parent = nullptr);
    void reload();

signals:
    void backClicked();

private:
    QList<SavedMatch> matches_;
    QListWidget* list_;
    QLabel* details_;
    QPushButton* replayButton_;
    QPushButton* deleteButton_;

    void showDetails();
};

#endif
