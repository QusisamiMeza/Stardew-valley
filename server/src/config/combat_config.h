#ifndef COMBAT_CONFIG_H
#define COMBAT_CONFIG_H

#include <cstdint>
#include <unordered_map>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct CombatConfig {
    uint16_t weapon_damage = 1;
    std::unordered_map<EnemyType, EnemyConfig> enemies;
};

#endif  // COMBAT_CONFIG_H
