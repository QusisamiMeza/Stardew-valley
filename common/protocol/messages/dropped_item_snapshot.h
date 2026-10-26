#ifndef DROPPED_ITEM_SNAPSHOT_H
#define DROPPED_ITEM_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct DroppedItemSnapshot {
    uint32_t entity_id;
    ItemType item_type;
    float pos_x;
    float pos_y;
};

#endif  // DROPPED_ITEM_SNAPSHOT_H
