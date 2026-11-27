// StructureVisuals.h
// Turns each custom data structure into a list of VisualNode by walking its
// REAL nodes through read-only pointers (head(), next, prev...).
// Used by the Data Structure Inspector and the Academic Sandbox.

#ifndef CARDCLASH_STRUCTUREVISUALS_H
#define CARDCLASH_STRUCTUREVISUALS_H

#include <QString>
#include <vector>

#include "../datastructures/CardStack.h"
#include "../datastructures/CircularLinkedList.h"
#include "../datastructures/DoublyLinkedList.h"
#include "../datastructures/PlayerQueue.h"
#include "../datastructures/SinglyLinkedList.h"
#include "StructureCanvas.h"

namespace StructureVisuals {

std::vector<VisualNode> hand(const SinglyLinkedList& list);
// 'replayCursor' adds a "cursor" label on the node the replay viewer is at.
std::vector<VisualNode> history(const DoublyLinkedList& list, bool showCursor);
std::vector<VisualNode> players(const CircularLinkedList& list);
// faceDown = true hides the card faces (draw pile during a match).
std::vector<VisualNode> stack(const CardStack& stack, bool faceDown);
std::vector<VisualNode> queue(const PlayerQueue& queue);

QString describe(const OperationInfo& op);   // "insertAtEnd · O(1) · node 14 · ok"

}

#endif
