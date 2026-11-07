#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include "config/combat_config.h"
#include "config/economy_config.h"
#include "config/player_config.h"
#include "config/session_config.h"
#include "config/time_config.h"

// Valores numericos parametrizables del juego. Los defaults son los que el
// server tenia hardcodeados. Despues hay que hacer un GameConfigParser.
struct GameConfig {
    SessionConfig session;
    TimeConfig time;
    PlayerConfig player;
    CombatConfig combat;
    EconomyConfig economy;
};

#endif  // GAME_CONFIG_H
