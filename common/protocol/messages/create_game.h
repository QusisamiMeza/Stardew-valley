#ifndef CREATE_GAME_H
#define CREATE_GAME_H

#include <string>

#include "../../game_types.h"

struct CreateGame {
    std::string username;
    std::string player_name;
    PlayerAppearance appearance{};
    std::string game_name;
    std::string map_name;
    bool multiplayer = false;
};

#endif  // CREATE_GAME_H
