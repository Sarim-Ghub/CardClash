// AppBackground.h
// The background behind every page of the main window: a deep blue "aurora"
// with big soft colour blobs, light streaks and a faint dot pattern. It is painted once into
// a picture (QPixmap) and only painted again when the window size changes.

#ifndef CARDCLASH_APPBACKGROUND_H
#define CARDCLASH_APPBACKGROUND_H

#include <QPixmap>
#include <QWidget>

class AppBackground : public QWidget {
public:
    explicit AppBackground(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QPixmap cache_;
    void renderCache();
};

#endif
