#ifndef GAME_INFO_H
#define GAME_INFO_H

#include <string>
#include <vector>

#include "../../game_types.h"

struct GameInfo {
    std::string game_name;
    std::string owner_name;
    PlayerAppearance owner_appearance;
    bool multiplayer = false;
};

struct ListGames {};

struct GameList {
    std::vector<GameInfo> games;
};

#endif  // GAME_INFO_H
