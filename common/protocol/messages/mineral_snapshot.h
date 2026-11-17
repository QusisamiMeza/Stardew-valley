#ifndef MINERAL_SNAPSHOT_H
#define MINERAL_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct MineralSnapshot {
    uint32_t rock_id = 0;
    uint16_t zone_id = 0;
    ItemType mineral_type = ItemType::NONE;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    uint8_t hits_remaining = 0;
};

#endif  // MINERAL_SNAPSHOT_H

