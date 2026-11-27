// SetupPage.cpp

#include "SetupPage.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

SetupPage::SetupPage(QWidget* parent) : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(560);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* title = new QLabel("Local Multiplayer");
    title->setObjectName("title");
    auto* subtitle = new QLabel("Players share this computer. Cards stay hidden between turns.");
    subtitle->setObjectName("subtitle");
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(8);

    auto* countRow = new QHBoxLayout;
    countRow->addWidget(new QLabel("Number of players"));
    playerCount_ = new QSpinBox;
    playerCount_->setRange(2, 4);
    playerCount_->setValue(4);
    countRow->addStretch();
    countRow->addWidget(playerCount_);
    layout->addLayout(countRow);

    for (int i = 0; i < 4; i++) {
        rows_[i] = new QWidget;
        rows_[i]->setObjectName("row");
        auto* row = new QHBoxLayout(rows_[i]);
        row->setContentsMargins(0, 0, 0, 0);
        auto* seat = new QLabel("Seat " + QString::number(i + 1));
        seat->setObjectName("muted");
        seat->setFixedWidth(52);
        names_[i] = new QLineEdit;
        names_[i]->setMaxLength(16);
        names_[i]->setPlaceholderText("Player name");
        types_[i] = new QComboBox;
        types_[i]->addItems({"Human", "Computer"});
        types_[i]->setFixedWidth(130);
        row->addWidget(seat);
        row->addWidget(names_[i], 1);
        row->addWidget(types_[i]);
        layout->addWidget(rows_[i]);
    }

    error_ = new QLabel;
    error_->setObjectName("error");
    error_->setWordWrap(true);
    layout->addWidget(error_);

    auto* buttons = new QHBoxLayout;
    auto* back = new QPushButton("Back");
    auto* start = new QPushButton("Start Match");
    start->setObjectName("primary");
    buttons->addWidget(back);
    buttons->addStretch();
    buttons->addWidget(start);
    layout->addLayout(buttons);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(playerCount_, &QSpinBox::valueChanged, this, &SetupPage::updateRows);
    connect(back, &QPushButton::clicked, this, &SetupPage::backClicked);
    connect(start, &QPushButton::clicked, this, &SetupPage::onStart);
    prepare("Player", true);
}

void SetupPage::prepare(const QString& profileName, bool allHumans)
{
    const char* defaults[4] = {"Player 1", "Sara", "Hamza", "Zoya"};
    for (int i = 0; i < 4; i++) {
        names_[i]->setText(i == 0 ? profileName : defaults[i]);
        types_[i]->setCurrentIndex(allHumans || i == 0 ? 0 : 1);
    }
    error_->clear();
    updateRows();
}

void SetupPage::showError(const QString& message)
{
    error_->setText(message);
}

void SetupPage::updateRows()
{
    for (int i = 0; i < 4; i++) {
        rows_[i]->setVisible(i < playerCount_->value());
    }
}

void SetupPage::onStart()
{
    // Validate here for instant feedback; the engine validates again.
    QList<SeatConfig> seats;
    int humans = 0;
    for (int i = 0; i < playerCount_->value(); i++) {
        QString name = names_[i]->text().trimmed();
        if (name.isEmpty()) {
            showError("Seat " + QString::number(i + 1) + " needs a name.");
            names_[i]->setFocus();
            return;
        }
        for (const SeatConfig& other : seats) {
            if (other.name.compare(name, Qt::CaseInsensitive) == 0) {
                showError("Two players cannot both be called \"" + name + "\".");
                names_[i]->setFocus();
                return;
            }
        }
        SeatConfig seat;
        seat.name = name;
        seat.isComputer = types_[i]->currentIndex() == 1;
        if (!seat.isComputer) {
            humans++;
        }
        seats.append(seat);
    }
    if (humans == 0) {
        showError("At least one seat must be a human player.");
        return;
    }
    error_->clear();
    emit startRequested(seats);
}
