#ifndef ENEMY_SNAPSHOT_H
#define ENEMY_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct EnemySnapshot {
    uint32_t enemy_id;
    EnemyType type;
    float pos_x;
    float pos_y;
    uint8_t health_percent;
    Direction direction;
    EnemyState state;
};

#endif  // ENEMY_SNAPSHOT_H
