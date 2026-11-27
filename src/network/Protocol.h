// Protocol.h
// The LAN message format shared by NetworkHost and NetworkClient.
//
// Every message is ONE line of compact JSON followed by '\n', for example
//   {"type":"action","msgId":7,"action":"play","cardId":42,"color":4}
//
// Each sender numbers its messages (msgId 1, 2, 3, ...). A receiver ignores
// any message whose msgId is not larger than the last one it accepted, so a
// message that arrives twice is never applied twice.
//
// Message types
//   client -> host : hello, ready, action, leave
//   host -> client : welcome, reject, queued, lobby, state, tick, notice, kicked, closed

#ifndef CARDCLASH_PROTOCOL_H
#define CARDCLASH_PROTOCOL_H

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include "../engine/TableView.h"

namespace Protocol {

const int VERSION = 1;
const quint16 DEFAULT_PORT = 45454;        // TCP, the room itself
const quint16 DISCOVERY_PORT = 45455;      // UDP, "is there a room on this network?"
const int MAX_LINE_BYTES = 512 * 1024;     // a longer line is treated as an attack / bug
const QByteArray DISCOVER_REQUEST = "CARDCLASH_DISCOVER_V1";

// Framing
QByteArray encode(const QJsonObject& message);
// Takes complete lines out of 'buffer' and parses them. Lines that are not
// valid JSON objects are counted in 'badLines' and skipped.
// Returns false if the buffer grew beyond MAX_LINE_BYTES without a newline.
bool takeMessages(QByteArray& buffer, QList<QJsonObject>& out, int& badLines);

// Player names travel inside replay snapshots ("A:[x]|B:[y]"), so these
// characters are not allowed in a LAN name.
QString cleanName(const QString& name, QString& error);

// Room codes: 6 characters, easy to read aloud (no 0/O, 1/I).
QString makeRoomCode();

// Cards / moves / table views <-> JSON. The "from" functions validate
// everything and return false on bad input from the network.
QJsonObject cardToJson(const Card& card);
bool cardFromJson(const QJsonObject& json, Card& out);
QJsonObject moveToJson(const MoveRecord& move);
bool moveFromJson(const QJsonObject& json, MoveRecord& out);
QJsonObject viewToJson(const TableView& view);
bool viewFromJson(const QJsonObject& json, TableView& out);

}

#endif
