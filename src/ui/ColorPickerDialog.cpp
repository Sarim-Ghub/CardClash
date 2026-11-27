// ColorPickerDialog.cpp

#include "ColorPickerDialog.h"

#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "Theme.h"

ColorPickerDialog::ColorPickerDialog(QWidget* parent)
    : QDialog(parent), chosen_(CardColor::Wild)
{
    setWindowTitle("Choose a colour");
    setModal(true);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 20);
    auto* title = new QLabel("Choose the new colour");
    title->setObjectName("sectionTitle");
    layout->addWidget(title, 0, Qt::AlignHCenter);

    auto* grid = new QGridLayout;
    grid->setSpacing(12);
    const CardColor colors[4] = {CardColor::Red, CardColor::Blue,
                                 CardColor::Green, CardColor::Yellow};
    for (int i = 0; i < 4; i++) {
        CardColor color = colors[i];
        auto* button = new QPushButton(Theme::cardColorName(color));
        button->setFixedSize(120, 70);
        QString textColor = color == CardColor::Yellow ? "#1B1E22" : "#FFFFFF";
        button->setStyleSheet(QString("QPushButton { background: %1; color: %2; border: none;"
                                      " border-radius: 14px; font-size: 16px; font-weight: 700; }"
                                      "QPushButton:hover { border: 3px solid #F2EDE4; }")
                                  .arg(Theme::cardColor(color).name(), textColor));
        connect(button, &QPushButton::clicked, this, [this, color]() {
            chosen_ = color;
            accept();
        });
        grid->addWidget(button, i / 2, i % 2);
    }
    layout->addLayout(grid);

    auto* cancel = new QPushButton("Cancel");
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(cancel);
}

CardColor ColorPickerDialog::pick(QWidget* parent)
{
    ColorPickerDialog dialog(parent);
    if (dialog.exec() == QDialog::Accepted) {
        return dialog.chosen_;
    }
    return CardColor::Wild;
}
