// Theme.cpp

#include "Theme.h"

#include <QApplication>
#include <QPalette>

namespace Theme {

QColor cardColor(CardColor color)
{
    switch (color) {
    case CardColor::Red:    return CardRed;
    case CardColor::Blue:   return CardBlue;
    case CardColor::Green:  return CardGreen;
    case CardColor::Yellow: return CardYellow;
    case CardColor::Wild:   return CardWild;
    }
    return CardWild;
}

QString cardColorName(CardColor color)
{
    return QString::fromStdString(colorToString(color));
}

void applyPalette()
{
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#16181B"));
    palette.setColor(QPalette::Base, QColor("#1B1E22"));
    palette.setColor(QPalette::AlternateBase, QColor("#22262A"));
    palette.setColor(QPalette::Button, QColor("#272B30"));
    palette.setColor(QPalette::WindowText, QColor("#F2EDE4"));
    palette.setColor(QPalette::Text, QColor("#F2EDE4"));
    palette.setColor(QPalette::ButtonText, QColor("#F2EDE4"));
    palette.setColor(QPalette::Highlight, QColor("#7B6BEE"));
    palette.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    palette.setColor(QPalette::ToolTipBase, QColor("#22262A"));
    palette.setColor(QPalette::ToolTipText, QColor("#F2EDE4"));
    QApplication::setPalette(palette);
}

QString styleSheet()
{
    return R"(
/* Pages are see-through: the painted AppBackground shows behind them.
   Windows and dialogs get the dark colour from the palette (main.cpp). */
QWidget {
    color: #F2EDE4;
    font-family: "Segoe UI", "Inter", "Noto Sans", sans-serif;
    font-size: 14px;
}
QLabel { background: transparent; }
QStackedWidget { background: transparent; }
QScrollArea > QWidget#qt_scrollarea_viewport { background: transparent; }
QDialog, QMessageBox { background: #16181B; }
QToolTip { background: #22262A; color: #F2EDE4; border: 1px solid #33383E; padding: 4px; }
QMenu { background: #22262A; border: 1px solid #33383E; }
QLabel#title { font-size: 28px; font-weight: 700; }
QLabel#subtitle { color: #9AA39E; font-size: 14px; }
QLabel#sectionTitle { font-size: 18px; font-weight: 600; }
QLabel#muted { color: #9AA39E; }
QLabel#error { color: #FF8A8E; }

/* ---- "Liquid glass" look ----
   Qt style sheets cannot blur, so the glass effect is faked with
   see-through gradients, a bright top edge (light catching the glass) and a
   thin white border. The colourful AppBackground shines through. */
QFrame#panel {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 rgba(255, 255, 255, 22), stop:1 rgba(255, 255, 255, 8));
    border: 1px solid rgba(255, 255, 255, 38);
    border-top-color: rgba(255, 255, 255, 70);
    border-radius: 20px;
}

QPushButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 rgba(255, 255, 255, 40), stop:0.5 rgba(255, 255, 255, 16), stop:1 rgba(255, 255, 255, 10));
    color: #F7F4FF;
    border: 1px solid rgba(255, 255, 255, 45);
    border-top-color: rgba(255, 255, 255, 95);
    border-radius: 14px;
    padding: 10px 18px;
    font-weight: 600;
}
QPushButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 rgba(255, 255, 255, 62), stop:0.5 rgba(255, 255, 255, 28), stop:1 rgba(255, 255, 255, 18));
    border-color: rgba(255, 255, 255, 80);
    border-top-color: rgba(255, 255, 255, 140);
}
QPushButton:pressed { background: rgba(255, 255, 255, 12); }
QPushButton:checked {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 rgba(150, 130, 255, 120), stop:1 rgba(110, 90, 230, 80));
    border-color: rgba(190, 175, 255, 150);
}
QPushButton:disabled {
    color: rgba(255, 255, 255, 80);
    background: rgba(255, 255, 255, 8);
    border-color: rgba(255, 255, 255, 18);
}
QPushButton#primary {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #B3A6FF, stop:0.45 #8170F5, stop:1 #5B49D6);
    border: 1px solid rgba(255, 255, 255, 90);
    border-top-color: rgba(255, 255, 255, 190);
    color: #FFFFFF;
}
QPushButton#primary:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
        stop:0 #C4BAFF, stop:0.45 #9283FF, stop:1 #6A58E6);
}
QPushButton#primary:disabled {
    background: rgba(123, 107, 238, 45); color: rgba(255, 255, 255, 90);
    border-color: rgba(160, 145, 255, 50);
}
QPushButton#danger {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 rgba(255, 110, 120, 90), stop:1 rgba(200, 50, 60, 60));
    border: 1px solid rgba(255, 150, 155, 90); border-top-color: rgba(255, 200, 200, 150);
    color: #FFE3E4;
}
QPushButton#danger:hover { background: rgba(229, 72, 77, 130); }
QPushButton#clash {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFE08A, stop:0.5 #F5B83D, stop:1 #D99412);
    color: #2A1C00; border: 1px solid rgba(255, 255, 255, 120); border-top-color: rgba(255, 255, 255, 220);
    font-size: 15px; font-weight: 800; letter-spacing: 1px;
}
QPushButton#clash:hover { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #FFEBB0, stop:1 #F5B83D); }
QPushButton#clash:disabled {
    background: rgba(245, 184, 61, 35); color: rgba(255, 230, 170, 90); border-color: rgba(245, 184, 61, 50);
}
QPushButton#menu { text-align: left; padding: 8px 20px; font-size: 15px; }

QLineEdit, QComboBox, QSpinBox {
    background: rgba(0, 0, 0, 70);
    border: 1px solid rgba(255, 255, 255, 40);
    border-radius: 11px;
    padding: 7px 10px;
    selection-background-color: #7B6BEE;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: #A99BFF; }
QComboBox QAbstractItemView { background: #22262A; border: 1px solid #33383E; }
QComboBox::drop-down { border: none; width: 26px; background: transparent; }
QComboBox::down-arrow { image: url(:/icons/arrow_down.png); width: 10px; height: 8px; }
QSpinBox::up-button, QSpinBox::down-button { border: none; width: 18px; background: rgba(255, 255, 255, 20); }
QSpinBox::up-button:hover, QSpinBox::down-button:hover { background: rgba(255, 255, 255, 45); }
QSpinBox::up-arrow { image: url(:/icons/arrow_up.png); width: 10px; height: 8px; }
QSpinBox::down-arrow { image: url(:/icons/arrow_down.png); width: 10px; height: 8px; }
QWidget#row { background: transparent; }

QCheckBox { spacing: 8px; background: transparent; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid rgba(255, 255, 255, 70); border-radius: 5px; background: rgba(0, 0, 0, 60); }
QCheckBox::indicator:checked { background: #7B6BEE; border-color: #8B7CF6; }

QListWidget, QTextBrowser, QTableWidget {
    background: rgba(0, 0, 0, 75);
    border: 1px solid rgba(255, 255, 255, 30);
    border-radius: 12px;
    padding: 6px;
}
QListWidget::item { padding: 5px 6px; border-radius: 6px; }
QListWidget::item:selected { background: #34306A; }
QHeaderView::section {
    background: rgba(255, 255, 255, 18); color: #9AA39E; border: none; padding: 6px; font-weight: 600;
}
QTableWidget { gridline-color: rgba(255, 255, 255, 25); }

QScrollArea { border: none; background: transparent; }
QScrollBar:horizontal, QScrollBar:vertical { background: transparent; height: 10px; width: 10px; }
QScrollBar::handle { background: rgba(255, 255, 255, 60); border-radius: 5px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: rgba(255, 255, 255, 10); border-radius: 5px; }

QSlider::groove:horizontal { height: 6px; background: rgba(255, 255, 255, 35); border-radius: 3px; }
QSlider::handle:horizontal { background: #8B7CF6; width: 16px; margin: -5px 0; border-radius: 8px; }
QToolTip { background: #272B30; color: #F2EDE4; border: 1px solid #3A3F45; }
)";
}

}
