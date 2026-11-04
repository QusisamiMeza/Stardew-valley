#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <array>
#include <unordered_map>

#include "../../../../common/protocol/messages.h"

constexpr std::array<ItemType, 4> STARTING_TOOLS = {ItemType::PICKAXE, ItemType::WATERING_CAN,
                                                    ItemType::HOE, ItemType::SWORD};

// Energia que cuesta cada golpe de herramienta. El enunciado dice que toda
// accion cansa pero no fija el numero: queda como constante hasta que salga
// del .toml junto con el resto del GameConfig.
constexpr uint16_t TOOL_ENERGY_COST = 2;

enum class DaySpeed { SLOW = 0, MEDIUM, FAST };

struct PlayerConfig {
    uint16_t life{};
    uint16_t energy{};
    uint16_t players_weapon_damage{};
};

struct EnemyStats {
    uint16_t life{};
    uint16_t damage{};
};

struct GameConfig {
    int max_players{};
    DaySpeed day_speed{};
    PlayerConfig player_config{};

    std::unordered_map<EnemyType, EnemyStats> enemies;
};

#endif
