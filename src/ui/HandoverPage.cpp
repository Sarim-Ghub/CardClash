// HandoverPage.cpp

#include "HandoverPage.h"

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

HandoverPage::HandoverPage(QWidget* parent) : QWidget(parent), clashPlayerId_(-1)
{
    auto* outer = new QVBoxLayout(this);
    outer->addStretch(1);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(460);
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(30, 28, 30, 28);
    layout->setSpacing(14);

    title_ = new QLabel;
    title_->setObjectName("title");
    title_->setAlignment(Qt::AlignCenter);
    title_->setWordWrap(true);
    hint_ = new QLabel("Cards are hidden. Only the named player should look at the screen.");
    hint_->setObjectName("subtitle");
    hint_->setAlignment(Qt::AlignCenter);
    hint_->setWordWrap(true);

    clashButton_ = new QPushButton;
    clashButton_->setObjectName("clash");
    clashButton_->setMinimumHeight(46);

    auto* ready = new QPushButton("Show my cards");
    ready->setObjectName("primary");
    ready->setMinimumHeight(48);

    layout->addWidget(title_);
    layout->addWidget(hint_);
    layout->addSpacing(6);
    layout->addWidget(clashButton_);
    layout->addWidget(ready);
    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(ready, &QPushButton::clicked, this, &HandoverPage::readyClicked);
    connect(clashButton_, &QPushButton::clicked, this, [this]() {
        clashButton_->hide();
        emit clashClicked(clashPlayerId_);
    });
}

void HandoverPage::prepare(const QString& nextPlayer, int clashPlayerId,
                           const QString& clashPlayerName)
{
    title_->setText("Pass the device to " + nextPlayer);
    clashPlayerId_ = clashPlayerId;
    if (clashPlayerId >= 0) {
        clashButton_->setText(clashPlayerName + ", call CLASH! before handing over");
        clashButton_->show();
    } else {
        clashButton_->hide();
    }
}
