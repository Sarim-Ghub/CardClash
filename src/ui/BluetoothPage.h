// BluetoothPage.h
// Optional Bluetooth screen: adapter check, device scan and a real RFCOMM
// connection test between two CardClash computers. Matches themselves use
// LAN, and the page offers LAN when Bluetooth cannot be used.

#ifndef CARDCLASH_BLUETOOTHPAGE_H
#define CARDCLASH_BLUETOOTHPAGE_H

#include <QWidget>

class BluetoothManager;
class QLabel;
class QListWidget;
class QPushButton;

class BluetoothPage : public QWidget {
    Q_OBJECT

public:
    explicit BluetoothPage(QWidget* parent = nullptr);
    void prepare(const QString& playerName);

signals:
    void backClicked();
    void useLanClicked();

private:
    BluetoothManager* manager_;
    QString playerName_;
    QLabel* adapter_;
    QListWidget* devices_;
    QLabel* log_;
    QPushButton* scan_;
    QPushButton* wait_;
    QPushButton* connect_;

    void check();
    void say(const QString& text, bool error);
};

#endif
