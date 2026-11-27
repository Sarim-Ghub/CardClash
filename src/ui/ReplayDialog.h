// ReplayDialog.h
// Read-only replay of a match. The moves are copied into this dialog's own
// DoublyLinkedList, and the buttons only move its replay cursor with the
// prev / next pointers. The records themselves are never changed.

#ifndef CARDCLASH_REPLAYDIALOG_H
#define CARDCLASH_REPLAYDIALOG_H

#include <QDialog>
#include <vector>

#include "../datastructures/DoublyLinkedList.h"

class QCheckBox;
class QLabel;
class QPushButton;
class QTimer;
class StructureCanvas;

class ReplayDialog : public QDialog {
    Q_OBJECT

public:
    ReplayDialog(const std::vector<MoveRecord>& moves, const QString& title, QWidget* parent = nullptr);

private:
    DoublyLinkedList history_;
    int position_;               // 1-based index of the cursor (for the label)

    QLabel* positionLabel_;
    QLabel* moveLabel_;
    QLabel* stateLabel_;
    QLabel* colorDot_;
    QCheckBox* revealHands_;
    StructureCanvas* canvas_;
    QPushButton* firstButton_;
    QPushButton* prevButton_;
    QPushButton* nextButton_;
    QPushButton* lastButton_;
    QPushButton* playButton_;
    QTimer* autoPlay_;

    void showCurrent();
    void goFirst();
    void goPrevious();
    void goNext();
    void goLast();
};

#endif
