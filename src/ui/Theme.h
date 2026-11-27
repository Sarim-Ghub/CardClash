// Theme.h
// All colours and the application style sheet (QSS) in one place,
// so every screen looks consistent.

#ifndef CARDCLASH_THEME_H
#define CARDCLASH_THEME_H

#include <QColor>
#include <QString>

#include "../models/Card.h"

namespace Theme {

// Surfaces
const QColor Background("#16181B");   // dark graphite
const QColor Panel("#1F2226");
const QColor PanelRaised("#272B30");
const QColor Border("#33383E");
const QColor Table("#0F5A44");        // deep emerald table
const QColor TableEdge("#0B4535");

// Text
const QColor Text("#F2EDE4");         // warm off-white
const QColor TextMuted("#9AA39E");

// Accents
const QColor Accent("#8B7CF6");       // muted purple
const QColor AccentEmerald("#34C38F");
const QColor Danger("#E5484D");

// Card colours
const QColor CardRed("#E5484D");
const QColor CardBlue("#3E7BFA");
const QColor CardGreen("#2FB36D");
const QColor CardYellow("#F5B83D");
const QColor CardWild("#26292E");
const QColor CardBack("#1B1E22");

QColor cardColor(CardColor color);
QString cardColorName(CardColor color);
QString styleSheet();
void applyPalette();          // dark window colours for every window and dialog

}

#endif
