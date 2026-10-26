#ifndef WORLD_OBJECT_SNAPSHOT_H
#define WORLD_OBJECT_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct WorldObjectSnapshot {
    uint32_t object_id;
    ObjectType type;
    float pos_x;
    float pos_y;
};

#endif  // WORLD_OBJECT_SNAPSHOT_H
