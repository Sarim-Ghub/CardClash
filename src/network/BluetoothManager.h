// BluetoothManager.h
// Optional Bluetooth support (Phase 6), built on Qt Bluetooth.
//
// What it really does:
//   * checks if this computer has a Bluetooth adapter and if it is turned on
//   * scans for nearby Bluetooth devices
//   * opens an RFCOMM connection between two CardClash computers and
//     exchanges a hello message (a real connection test, never faked)
//
// Full matches are played over LAN / Wi-Fi in this version. When Bluetooth
// is missing or switched off, the screen says so and offers LAN instead.
// If Qt Bluetooth was not available at build time, every call reports that.

#ifndef CARDCLASH_BLUETOOTHMANAGER_H
#define CARDCLASH_BLUETOOTHMANAGER_H

#include <QObject>
#include <QString>

class BluetoothManager : public QObject {
    Q_OBJECT

public:
    explicit BluetoothManager(QObject* parent = nullptr);
    ~BluetoothManager() override;

    static bool isCompiledIn();
    // Returns a sentence for the user; 'ready' is true if Bluetooth can be used.
    QString checkAdapter(bool& ready) const;

    void startScan();
    void startServer(const QString& playerName);    // wait for another CardClash
    void connectTo(const QString& address, const QString& playerName);
    void stop();

signals:
    void deviceFound(const QString& name, const QString& address);
    void scanFinished(int count);
    void status(const QString& text);
    void connectedTo(const QString& otherPlayer);  // hello exchanged successfully
    void failed(const QString& reason);

private:
    struct Impl;
    Impl* d_;
};

#endif
