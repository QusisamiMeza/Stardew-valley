#ifndef TRAP_SNAPSHOT_H
#define TRAP_SNAPSHOT_H

#include <cstdint>

#include "../../game_types.h"
#include "../protocol_enums.h"

struct TrapSnapshot {
    uint32_t trap_id = 0;
    uint16_t zone_id = 0;
    TrapType type = TrapType::SPIKES;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    Direction facing = Direction::NONE;
    bool active = false;
    uint16_t phase_left_ms = 0;
    uint16_t phase_total_ms = 0;
};

#endif  // TRAP_SNAPSHOT_H
