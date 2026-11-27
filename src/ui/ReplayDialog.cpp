// ReplayDialog.cpp

#include "ReplayDialog.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

#include "StructureCanvas.h"
#include "Theme.h"

namespace {
// Snapshot format: top=..;color=..;dir=CW;current=..;draw=N;hands=A:[x,y]|B:[z]
QMap<QString, QString> parseSnapshot(const QString& text)
{
    QMap<QString, QString> values;
    for (const QString& part : text.split(';')) {
        int eq = part.indexOf('=');
        if (eq > 0) {
            values[part.left(eq)] = part.mid(eq + 1);
        }
    }
    return values;
}

QColor colorFromName(const QString& name)
{
    if (name == "Red") return Theme::CardRed;
    if (name == "Blue") return Theme::CardBlue;
    if (name == "Green") return Theme::CardGreen;
    if (name == "Yellow") return Theme::CardYellow;
    return Theme::TextMuted;
}
}

ReplayDialog::ReplayDialog(const std::vector<MoveRecord>& moves, const QString& title, QWidget* parent)
    : QDialog(parent), position_(0)
{
    setWindowTitle("Replay: " + title);
    resize(1000, 640);

    // Copy the records into our own doubly linked list (append = O(1) each).
    for (const MoveRecord& r : moves) {
        history_.append(r);
    }
    history_.setLocked(true);     // replay is read-only

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    auto* heading = new QLabel("Replay");
    heading->setObjectName("title");
    positionLabel_ = new QLabel;
    positionLabel_->setObjectName("subtitle");
    layout->addWidget(heading);
    layout->addWidget(positionLabel_);

    moveLabel_ = new QLabel;
    moveLabel_->setStyleSheet("font-size: 20px; font-weight: 700;");
    layout->addWidget(moveLabel_);

    auto* stateRow = new QHBoxLayout;
    colorDot_ = new QLabel;
    colorDot_->setFixedSize(18, 18);
    stateLabel_ = new QLabel;
    stateLabel_->setTextFormat(Qt::RichText);
    stateLabel_->setWordWrap(true);
    stateRow->addWidget(colorDot_, 0, Qt::AlignTop);
    stateRow->addWidget(stateLabel_, 1);
    layout->addLayout(stateRow);

    revealHands_ = new QCheckBox("Show every player's cards (only do this after the match)");
    layout->addWidget(revealHands_);

    canvas_ = new StructureCanvas;
    auto* scroll = new QScrollArea;
    scroll->setWidget(canvas_);
    scroll->setWidgetResizable(true);
    scroll->setMinimumHeight(190);
    scroll->setStyleSheet("QScrollArea { background: #1B1E22; border: 1px solid #2C3035; border-radius: 12px; }");
    auto* canvasTitle = new QLabel("History list around the cursor (prev / next pointers)");
    canvasTitle->setObjectName("muted");
    layout->addWidget(canvasTitle);
    layout->addWidget(scroll, 1);

    auto* buttons = new QHBoxLayout;
    firstButton_ = new QPushButton(QString::fromUtf8("⏮  First"));
    prevButton_ = new QPushButton(QString::fromUtf8("◀  Previous"));
    playButton_ = new QPushButton(QString::fromUtf8("▶  Auto play"));
    playButton_->setCheckable(true);
    nextButton_ = new QPushButton(QString::fromUtf8("Next  ▶"));
    nextButton_->setObjectName("primary");
    lastButton_ = new QPushButton(QString::fromUtf8("Last  ⏭"));
    auto* close = new QPushButton("Close");
    buttons->addWidget(firstButton_);
    buttons->addWidget(prevButton_);
    buttons->addWidget(playButton_);
    buttons->addWidget(nextButton_);
    buttons->addWidget(lastButton_);
    buttons->addStretch();
    buttons->addWidget(close);
    layout->addLayout(buttons);

    autoPlay_ = new QTimer(this);
    autoPlay_->setInterval(900);
    connect(autoPlay_, &QTimer::timeout, this, [this]() {
        if (!history_.replayNext()) {
            playButton_->setChecked(false);
            return;
        }
        position_++;
        showCurrent();
    });
    connect(playButton_, &QPushButton::toggled, this, [this](bool on) {
        if (on) autoPlay_->start(); else autoPlay_->stop();
    });
    connect(firstButton_, &QPushButton::clicked, this, &ReplayDialog::goFirst);
    connect(prevButton_, &QPushButton::clicked, this, &ReplayDialog::goPrevious);
    connect(nextButton_, &QPushButton::clicked, this, &ReplayDialog::goNext);
    connect(lastButton_, &QPushButton::clicked, this, &ReplayDialog::goLast);
    connect(revealHands_, &QCheckBox::toggled, this, &ReplayDialog::showCurrent);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);

    goFirst();
}

void ReplayDialog::goFirst()
{
    if (history_.replayFirst()) position_ = 1;
    showCurrent();
}

void ReplayDialog::goPrevious()
{
    if (history_.replayPrevious()) position_--;
    showCurrent();
}

void ReplayDialog::goNext()
{
    if (history_.replayNext()) position_++;
    showCurrent();
}

void ReplayDialog::goLast()
{
    if (history_.replayLast()) position_ = history_.size();
    showCurrent();
}

void ReplayDialog::showCurrent()
{
    const MoveRecord* r = history_.replayCurrent();
    const HistoryNode* cursor = history_.replayCursor();
    firstButton_->setEnabled(cursor && cursor->prev);
    prevButton_->setEnabled(cursor && cursor->prev);
    nextButton_->setEnabled(cursor && cursor->next);
    lastButton_->setEnabled(cursor && cursor->next);
    if (r == nullptr) {
        positionLabel_->setText("This match has no recorded moves.");
        moveLabel_->clear();
        stateLabel_->clear();
        return;
    }

    positionLabel_->setText("Move " + QString::number(position_) + " of " + QString::number(history_.size()));
    QString move = "#" + QString::number(r->moveId) + "  " + QString::fromStdString(r->playerName) + "  "
                   + QString::fromStdString(r->action);
    if (!r->cardInfo.empty()) {
        move += "  " + QString::fromStdString(r->cardInfo);
    }
    moveLabel_->setText(move);

    // State after this move
    QMap<QString, QString> s = parseSnapshot(QString::fromStdString(r->stateSnapshot));
    colorDot_->setStyleSheet(QString("background: %1; border-radius: 9px;").arg(colorFromName(s["color"]).name()));
    QString text = "<b>Top card:</b> " + s["top"].toHtmlEscaped() + " &nbsp; <b>Colour:</b> " + s["color"]
                   + " &nbsp; <b>Direction:</b> " + (s["dir"] == "CW" ? "clockwise" : "counter-clockwise")
                   + " &nbsp; <b>Turn of:</b> " + s["current"].toHtmlEscaped()
                   + " &nbsp; <b>Draw pile:</b> " + s["draw"] + " cards<br>";
    for (const QString& handText : s["hands"].split('|', Qt::SkipEmptyParts)) {
        int colon = handText.indexOf(':');
        QString name = handText.left(colon);
        QString cards = handText.mid(colon + 2);          // skip ":["
        cards.chop(1);                                     // remove "]"
        int count = cards.isEmpty() ? 0 : static_cast<int>(cards.split(',').size());
        text += "<b>" + name.toHtmlEscaped() + "</b>: " + QString::number(count) + " cards";
        if (revealHands_->isChecked() && !cards.isEmpty()) {
            text += " &nbsp;<span style='color:#9AA39E'>(" + cards.toHtmlEscaped() + ")</span>";
        }
        text += "<br>";
    }
    stateLabel_->setText(text);

    // Draw up to 3 nodes on each side of the cursor, walking prev / next.
    const HistoryNode* start = cursor;
    for (int i = 0; i < 3 && start->prev != nullptr; i++) {
        start = start->prev;
    }
    std::vector<VisualNode> nodes;
    const HistoryNode* n = start;
    for (int i = 0; i < 7 && n != nullptr; i++, n = n->next) {
        VisualNode v;
        v.title = "#" + QString::number(n->record.moveId) + " " + QString::fromStdString(n->record.action);
        v.detail = QString::fromStdString(n->record.playerName);
        v.color = n == cursor ? Theme::Accent : Theme::TextMuted;
        v.highlighted = n == cursor;
        if (n == history_.head()) v.pointers << "head";
        if (n == history_.tail()) v.pointers << "tail";
        if (n == cursor) v.pointers << "cursor";
        nodes.push_back(v);
    }
    canvas_->setStructure(StructureCanvas::Layout::Doubly, nodes, "No moves");
    canvas_->setEnds(start->prev == nullptr, n == nullptr);
}
