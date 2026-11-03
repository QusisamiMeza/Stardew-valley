#ifndef JOIN_GAME_H
#define JOIN_GAME_H

#include <string>

#include "../../game_types.h"

struct JoinGame {
    std::string player_name;
    PlayerAppearance appearance{};
    std::string game_code;
    std::string token;
};

#endif  // JOIN_GAME_H
