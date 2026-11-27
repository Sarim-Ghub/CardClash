// MainMenuPage.cpp

#include "MainMenuPage.h"

#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>

#include "CardWidget.h"
#include "Theme.h"

LogoWidget::LogoWidget(QWidget* parent) : QWidget(parent)
{
    setFixedSize(500, 170);
}

void LogoWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    // Three fanned cards
    Card cards[3] = {Card(0, CardColor::Blue, CardType::Number, 7),
                     Card(1, CardColor::Red, CardType::Reverse),
                     Card(2, CardColor::Wild, CardType::WildDrawFour)};
    QRectF cardRect(-31, -46, 62, 92);
    for (int i = 0; i < 3; i++) {
        p.save();
        p.translate(70 + i * 16, 92);
        p.rotate(-18 + i * 18);
        CardWidget::paintCard(p, cardRect, cards[i], false);
        p.restore();
    }

    // Word mark
    QFont f("Segoe UI");
    f.setPixelSize(54);
    f.setWeight(QFont::Black);
    p.setFont(f);
    p.setPen(Theme::Text);
    p.drawText(QRectF(150, 40, 340, 70), Qt::AlignLeft | Qt::AlignVCenter, "Card");
    QFontMetrics fm(f);
    int cardWidth = fm.horizontalAdvance("Card");
    p.setPen(Theme::Accent);
    p.drawText(QRectF(150 + cardWidth, 40, 340, 70), Qt::AlignLeft | Qt::AlignVCenter, "Clash");

    QFont small("Segoe UI");
    small.setPixelSize(14);
    p.setFont(small);
    p.setPen(Theme::TextMuted);
    p.drawText(QRectF(152, 108, 270, 24), Qt::AlignLeft | Qt::AlignVCenter,
               "Match colours. Clash hard. Win.");
}

MainMenuPage::MainMenuPage(QWidget* parent) : QWidget(parent)
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 30, 40, 30);
    outer->addStretch(1);

    auto* logo = new LogoWidget;
    outer->addWidget(logo, 0, Qt::AlignHCenter);
    outer->addSpacing(8);

    auto* panel = new QFrame;
    panel->setObjectName("panel");
    panel->setFixedWidth(580);
    // Buttons sit in two columns so the menu also fits on a short screen
    // (for example a laptop with 150% Windows display scaling).
    auto* buttons = new QGridLayout(panel);
    buttons->setContentsMargins(18, 18, 18, 18);
    buttons->setHorizontalSpacing(10);
    buttons->setVerticalSpacing(7);
    int buttonCount = 0;

    auto makeButton = [&](const QString& text, const QString& hint, bool primary = false) {
        auto* b = new QPushButton(text);
        b->setObjectName(primary ? "primary" : "menu");
        b->setToolTip(hint);
        b->setMinimumHeight(38);
        if (primary) {
            buttons->addWidget(b, 0, 0, 1, 2);          // first row, both columns
        } else {
            int row = 1 + buttonCount / 2;
            int column = buttonCount % 2;
            buttons->addWidget(b, row, column);
            ++buttonCount;
        }
        return b;
    };

    QPushButton* play = makeButton("Play Now", "Quick match against two computer players", true);
    QPushButton* local = makeButton("Local Multiplayer", "2-4 players on this computer");
    QPushButton* create = makeButton("Create Room", "Host a LAN match for players on the same network");
    QPushButton* join = makeButton("Join Room", "Join a LAN match by room code or IP address");
    QPushButton* bluetooth = makeButton("Bluetooth", "Check Bluetooth and test a connection (optional)");
    QPushButton* history = makeButton("Match History", "Saved matches and replays");
    QPushButton* inspector = makeButton("Data Structure Inspector", "Offline demo of every data structure");
    QPushButton* sandbox = makeButton("Academic Sandbox", "Add, delete, search, update and display records");
    QPushButton* howTo = makeButton("How to Play", "Rules of CardClash");
    QPushButton* settings = makeButton("Settings", "Sound, animation, timer and profile");
    QPushButton* quit = makeButton("Quit", "Close CardClash");

    connect(create, &QPushButton::clicked, this, &MainMenuPage::createRoomClicked);
    connect(join, &QPushButton::clicked, this, &MainMenuPage::joinRoomClicked);
    connect(bluetooth, &QPushButton::clicked, this, &MainMenuPage::bluetoothClicked);

    connect(play, &QPushButton::clicked, this, &MainMenuPage::playNowClicked);
    connect(local, &QPushButton::clicked, this, &MainMenuPage::localMultiplayerClicked);
    connect(howTo, &QPushButton::clicked, this, &MainMenuPage::howToPlayClicked);
    connect(history, &QPushButton::clicked, this, &MainMenuPage::matchHistoryClicked);
    connect(inspector, &QPushButton::clicked, this, &MainMenuPage::inspectorDemoClicked);
    connect(sandbox, &QPushButton::clicked, this, &MainMenuPage::sandboxClicked);
    connect(settings, &QPushButton::clicked, this, &MainMenuPage::settingsClicked);
    connect(quit, &QPushButton::clicked, this, &MainMenuPage::quitClicked);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    auto* footer = new QLabel("Data Structures project · C++17 · Qt 6");
    footer->setObjectName("muted");
    outer->addWidget(footer, 0, Qt::AlignHCenter);
}
