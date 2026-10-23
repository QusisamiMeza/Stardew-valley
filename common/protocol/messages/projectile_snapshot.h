#ifndef PROJECTILE_SNAPSHOT_H
#define PROJECTILE_SNAPSHOT_H

#include <cstdint>

struct ProjectileSnapshot {
    uint32_t projectile_id;
    uint8_t type;
    float pos_x;
    float pos_y;
};

#endif  // PROJECTILE_SNAPSHOT_H
