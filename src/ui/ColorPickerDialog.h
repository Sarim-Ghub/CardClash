// ColorPickerDialog.h
// Asks the player which colour a Wild / Wild Draw Four card should take.

#ifndef CARDCLASH_COLORPICKERDIALOG_H
#define CARDCLASH_COLORPICKERDIALOG_H

#include <QDialog>

#include "../models/Card.h"

class ColorPickerDialog : public QDialog {
    Q_OBJECT

public:
    explicit ColorPickerDialog(QWidget* parent = nullptr);

    // Shows the dialog. Returns the chosen colour, or CardColor::Wild if
    // the player cancelled.
    static CardColor pick(QWidget* parent);

private:
    CardColor chosen_;
};

#endif
