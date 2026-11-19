#ifndef TRAP_H
#define TRAP_H

#include <cstdint>
#include <unordered_map>

#include "../../../../common/game_types.h"
#include "../utils/tile_pos.h"

enum class TrapType : uint8_t {
    SPIKES,
    FLAMETHROWER,
};

struct FlameSetup {
    TilePos damage_tile;
    Direction facing = Direction::NONE;
};

struct Trap {
    uint32_t id = 0;
    TrapType type = TrapType::SPIKES;
    TilePos tile;  // Celda de PISO donde hace daño (y donde se dibuja el fuego/pinche)
    Direction facing = Direction::NONE;  // DOWN (pared norte), UP (pared sur), RIGHT (pared oeste),
                                         // LEFT (pared este)
    float time_left = 0.0f;
    bool active = false;
    std::unordered_map<uint32_t, float> player_cooldowns;

    Trap(uint32_t trap_id, TrapType trap_type, TilePos trap_tile, Direction trap_facing):
            id(trap_id), type(trap_type), tile(trap_tile), facing(trap_facing) {}
};

#endif
