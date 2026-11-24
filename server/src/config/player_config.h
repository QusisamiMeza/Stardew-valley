#ifndef PLAYER_CONFIG_H
#define PLAYER_CONFIG_H

#include <cstdint>

struct PlayerConfig {
    uint16_t life = 100;
    uint16_t energy = 100;
    // Tiles por segundo.
    float speed = 3.5f;
    uint16_t tool_energy_cost = 2;
    uint16_t animal_energy_cost = 2;
    uint16_t merchant_energy_cost = 2;
    uint16_t sword_damage = 4;
};

#endif  // PLAYER_CONFIG_H
