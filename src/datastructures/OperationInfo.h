// OperationInfo.h
// Every custom data structure remembers its most recent operation.
// The Data Structure Inspector (Phase 4) reads this to highlight the node
// that was touched and to show the time complexity of the operation.

#ifndef CARDCLASH_OPERATIONINFO_H
#define CARDCLASH_OPERATIONINFO_H

#include <string>

struct OperationInfo {
    std::string name = "none";     // e.g. "insertAtEnd", "pop", "dequeue"
    std::string complexity = "-";  // e.g. "O(1)", "O(n)"
    int highlightedId = -1;        // id of the node involved, -1 if none
    bool success = true;           // false when the operation was rejected

    void set(const std::string& opName, const std::string& opComplexity,
             int id, bool ok)
    {
        name = opName;
        complexity = opComplexity;
        highlightedId = id;
        success = ok;
    }
};

#endif
