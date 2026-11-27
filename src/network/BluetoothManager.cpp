// BluetoothManager.cpp

#include "BluetoothManager.h"

#ifdef CARDCLASH_HAS_BLUETOOTH
#include <QBluetoothAddress>
#include <QBluetoothDeviceDiscoveryAgent>
#include <QBluetoothDeviceInfo>
#include <QBluetoothLocalDevice>
#include <QBluetoothServer>
#include <QBluetoothServiceInfo>
#include <QBluetoothSocket>
#include <QBluetoothUuid>
#endif

namespace {
// Our own service id, so we only talk to other CardClash computers.
const char* SERVICE_UUID = "6f1c2a10-4b7e-4d2a-9a51-c4a7d0c1a5e3";
const char* HELLO = "CARDCLASH_HELLO ";
const char* WELCOME = "CARDCLASH_WELCOME ";
}

#ifdef CARDCLASH_HAS_BLUETOOTH

struct BluetoothManager::Impl {
    QBluetoothDeviceDiscoveryAgent* agent = nullptr;
    QBluetoothServer* server = nullptr;
    QBluetoothServiceInfo service;
    QBluetoothSocket* socket = nullptr;
    QString name;
    int found = 0;
};

BluetoothManager::BluetoothManager(QObject* parent) : QObject(parent), d_(new Impl) {}

BluetoothManager::~BluetoothManager()
{
    stop();
    delete d_;
}

bool BluetoothManager::isCompiledIn()
{
    return true;
}

QString BluetoothManager::checkAdapter(bool& ready) const
{
    ready = false;
    QBluetoothLocalDevice local;
    if (!local.isValid()) {
        return "No Bluetooth adapter was found on this computer. Use LAN (Wi-Fi) to play together.";
    }
    if (local.hostMode() == QBluetoothLocalDevice::HostPoweredOff) {
        return "Bluetooth is turned off. Turn it on in the system settings, then press Check again.";
    }
    ready = true;
    return "Bluetooth is on: " + local.name() + " (" + local.address().toString() + ").";
}

void BluetoothManager::startScan()
{
    bool ready = false;
    QString text = checkAdapter(ready);
    if (!ready) {
        emit failed(text);
        return;
    }
    if (d_->agent == nullptr) {
        d_->agent = new QBluetoothDeviceDiscoveryAgent(this);
        connect(d_->agent, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, this,
                [this](const QBluetoothDeviceInfo& info) {
                    d_->found++;
                    emit deviceFound(info.name().isEmpty() ? "(no name)" : info.name(), info.address().toString());
                });
        connect(d_->agent, &QBluetoothDeviceDiscoveryAgent::finished, this,
                [this]() { emit scanFinished(d_->found); });
        connect(d_->agent, &QBluetoothDeviceDiscoveryAgent::errorOccurred, this,
                [this](QBluetoothDeviceDiscoveryAgent::Error) { emit failed("Scan failed: " + d_->agent->errorString()); });
    }
    d_->found = 0;
    emit status("Scanning for nearby Bluetooth devices ...");
    d_->agent->start(QBluetoothDeviceDiscoveryAgent::ClassicMethod);
}

void BluetoothManager::startServer(const QString& playerName)
{
    bool ready = false;
    QString text = checkAdapter(ready);
    if (!ready) {
        emit failed(text);
        return;
    }
    stop();
    d_->name = playerName;
    d_->server = new QBluetoothServer(QBluetoothServiceInfo::RfcommProtocol, this);
    connect(d_->server, &QBluetoothServer::newConnection, this, [this]() {
        QBluetoothSocket* socket = d_->server->nextPendingConnection();
        if (socket == nullptr) {
            return;
        }
        connect(socket, &QBluetoothSocket::readyRead, this, [this, socket]() {
            while (socket->canReadLine()) {
                QString line = QString::fromUtf8(socket->readLine()).trimmed();
                if (line.startsWith(HELLO)) {
                    socket->write(QByteArray(WELCOME) + d_->name.toUtf8() + "\n");
                    emit connectedTo(line.mid(QString(HELLO).size()));
                }
            }
        });
        connect(socket, &QBluetoothSocket::disconnected, socket, &QObject::deleteLater);
    });
    // Listen and publish the CardClash service so the other computer can find it.
    QBluetoothUuid uuid(QString::fromLatin1(SERVICE_UUID));
    d_->service = d_->server->listen(uuid, "CardClash");
    if (!d_->service.isValid()) {
        emit failed("Could not open a Bluetooth server (error code "
                    + QString::number(static_cast<int>(d_->server->error())) + ").");
        stop();
        return;
    }
    emit status("Waiting for another CardClash computer to connect over Bluetooth ...");
}

void BluetoothManager::connectTo(const QString& address, const QString& playerName)
{
    bool ready = false;
    QString text = checkAdapter(ready);
    if (!ready) {
        emit failed(text);
        return;
    }
    stop();
    d_->name = playerName;
    d_->socket = new QBluetoothSocket(QBluetoothServiceInfo::RfcommProtocol, this);
    connect(d_->socket, &QBluetoothSocket::connected, this, [this]() {
        d_->socket->write(QByteArray(HELLO) + d_->name.toUtf8() + "\n");
    });
    connect(d_->socket, &QBluetoothSocket::readyRead, this, [this]() {
        while (d_->socket->canReadLine()) {
            QString line = QString::fromUtf8(d_->socket->readLine()).trimmed();
            if (line.startsWith(WELCOME)) {
                emit connectedTo(line.mid(QString(WELCOME).size()));
            }
        }
    });
    connect(d_->socket, &QBluetoothSocket::errorOccurred, this, [this](QBluetoothSocket::SocketError) {
        emit failed("Bluetooth connection failed: " + d_->socket->errorString());
    });
    emit status("Connecting to " + address + " ...");
    d_->socket->connectToService(QBluetoothAddress(address), QBluetoothUuid(QString::fromLatin1(SERVICE_UUID)));
}

void BluetoothManager::stop()
{
    if (d_->agent != nullptr && d_->agent->isActive()) {
        d_->agent->stop();
    }
    if (d_->server != nullptr) {
        if (d_->service.isRegistered()) {
            d_->service.unregisterService();
        }
        d_->server->close();
        d_->server->deleteLater();
        d_->server = nullptr;
    }
    if (d_->socket != nullptr) {
        d_->socket->disconnect(this);
        d_->socket->abort();
        d_->socket->deleteLater();
        d_->socket = nullptr;
    }
}

#else   // ---------- built without Qt Bluetooth ----------

struct BluetoothManager::Impl {};

BluetoothManager::BluetoothManager(QObject* parent) : QObject(parent), d_(new Impl) {}
BluetoothManager::~BluetoothManager() { delete d_; }
bool BluetoothManager::isCompiledIn() { return false; }

QString BluetoothManager::checkAdapter(bool& ready) const
{
    ready = false;
    return "This copy of CardClash was built without Qt Bluetooth. Use LAN (Wi-Fi) to play together.";
}

void BluetoothManager::startScan()
{
    bool ready = false;
    emit failed(checkAdapter(ready));
}

void BluetoothManager::startServer(const QString&)
{
    startScan();
}

void BluetoothManager::connectTo(const QString&, const QString&)
{
    startScan();
}
void BluetoothManager::stop() {}

#endif
