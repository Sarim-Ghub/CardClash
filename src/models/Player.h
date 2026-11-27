// Player.h
// Plain information about one player. The player's hand is NOT stored here;
// it lives in the PlayerNode of the circular linked list.

#ifndef CARDCLASH_PLAYER_H
#define CARDCLASH_PLAYER_H

#include <string>

enum class PlayerStatus {
    Active,
    Disconnected   // skipped during turn rotation until reconnected
};

struct Player {
    int id = -1;
    std::string name;
    int score = 0;
    PlayerStatus status = PlayerStatus::Active;
    bool isComputer = false;

    Player() = default;
    Player(int playerId, const std::string& playerName)
        : id(playerId), name(playerName) {}
};

inline std::string statusToString(PlayerStatus status)
{
    return status == PlayerStatus::Active ? "Active" : "Disconnected";
}

#endif
