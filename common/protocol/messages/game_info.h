#ifndef GAME_INFO_H
#define GAME_INFO_H

#include <cstdint>
#include <string>
#include <vector>

#include "../../game_types.h"

struct ListGames {
    std::string username;
};

struct GameInfo {
    std::string game_name;
    std::string owner_name;
    PlayerAppearance owner_appearance{};
    bool multiplayer = false;
    std::string player_name;
    PlayerAppearance player_appearance{};
};

struct GameList {
    std::vector<GameInfo> games;
};

#endif  // GAME_INFO_H
