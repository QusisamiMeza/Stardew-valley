#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <cstddef>
#include <cstdint>
#include <unordered_map>

#include "../../common/protocol/protocol_enums.h"

// Valores numericos parametrizables del juego. Los defaults son los que el
// server tenia hardcodeados. Después hay que hacer un GameConfigParser

enum class DaySpeed : uint8_t { SLOW = 0, MEDIUM, FAST };

struct PlayerConfig {
    uint16_t life = 100;
    uint16_t energy = 100;
    uint16_t weapon_damage = 1;
    // Tiles por segundo.
    float speed = 3.5f;
    uint16_t tool_energy_cost = 2;
};

struct EnemyConfig {
    uint16_t life = 1;
    uint16_t damage = 1;
};

struct ItemPrices {
    uint32_t buy = 0;
    uint32_t sell = 0;
};

struct GameConfig {
    std::size_t max_players = 8;
    DaySpeed day_speed = DaySpeed::MEDIUM;
    PlayerConfig player;
    std::unordered_map<EnemyType, EnemyConfig> enemies;
    std::unordered_map<ItemType, ItemPrices> prices;
};

#endif  // GAME_CONFIG_H
