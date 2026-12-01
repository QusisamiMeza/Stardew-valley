#ifndef WORLD_OBJECT_SNAPSHOT_H
#define WORLD_OBJECT_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct WorldObjectSnapshot {
    uint32_t object_id = 0;
    uint16_t zone_id = 0;
    ObjectType type = ObjectType::CHEST;
    ItemType item_type = ItemType::NONE;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
};

#endif  // WORLD_OBJECT_SNAPSHOT_H
