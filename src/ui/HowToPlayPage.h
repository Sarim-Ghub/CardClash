// HowToPlayPage.h
// Rules of CardClash (same rules as the engine, see docs/WORKFLOW.md).

#ifndef CARDCLASH_HOWTOPLAYPAGE_H
#define CARDCLASH_HOWTOPLAYPAGE_H

#include <QWidget>

class HowToPlayPage : public QWidget {
    Q_OBJECT

public:
    explicit HowToPlayPage(QWidget* parent = nullptr);

signals:
    void backClicked();
};

#endif
