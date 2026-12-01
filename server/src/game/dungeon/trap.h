#ifndef TRAP_H
#define TRAP_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

#include "../../../../common/game_types.h"
#include "../../../../common/protocol/messages/trap_snapshot.h"
#include "../utils/tile_pos.h"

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

    TrapSnapshot to_snapshot(uint16_t zone_id, float phase_total_seconds) const {
        const uint16_t total_ms = seconds_to_ms(phase_total_seconds);
        const uint16_t left_ms = std::min(seconds_to_ms(time_left), total_ms);
        return TrapSnapshot{
                .trap_id = id,
                .zone_id = zone_id,
                .type = type,
                .pos_x = static_cast<float>(tile.x),
                .pos_y = static_cast<float>(tile.y),
                .facing = facing,
                .active = active,
                .phase_left_ms = left_ms,
                .phase_total_ms = total_ms,
        };
    }

private:
    static uint16_t seconds_to_ms(float seconds) {
        if (seconds <= 0.0f) {
            return 0;
        }
        const float ms = std::round(seconds * 1000.0f);
        if (ms >= static_cast<float>(UINT16_MAX)) {
            return UINT16_MAX;
        }
        return static_cast<uint16_t>(ms);
    }
};

#endif
