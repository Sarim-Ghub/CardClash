// LanPage.h
// "Create Room" and "Join Room" forms for LAN play.
//   Host:  your name + port -> opens a room.
//   Join:  your name + room code (found by a LAN search) or the host's IP.

#ifndef CARDCLASH_LANPAGE_H
#define CARDCLASH_LANPAGE_H

#include <QList>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class RoomDiscovery;

class LanPage : public QWidget {
    Q_OBJECT

public:
    explicit LanPage(QWidget* parent = nullptr);

    void prepare(bool hostMode, const QString& profileName);
    void showError(const QString& message);
    void showStatus(const QString& message);
    bool isHostMode() const { return hostMode_; }

signals:
    void hostRequested(const QString& name, quint16 port);
    void joinRequested(const QString& name, const QString& address, quint16 port);
    void backClicked();

private:
    bool hostMode_;
    bool joinAfterSearch_;
    QLabel* title_;
    QLabel* subtitle_;
    QLineEdit* name_;
    QSpinBox* port_;
    QList<QWidget*> joinWidgets_;
    QLineEdit* target_;
    QListWidget* rooms_;
    QPushButton* searchButton_;
    QPushButton* actionButton_;
    QLabel* status_;
    QLabel* error_;
    RoomDiscovery* discovery_;
    QWidget* panel_;

    void fitPanel();

    void onAction();
    void onSearch();
    void refreshRooms();
    void joinTarget(bool afterSearch);
};

#endif
