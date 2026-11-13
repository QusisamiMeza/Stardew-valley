#ifndef PROJECTILE_SNAPSHOT_H
#define PROJECTILE_SNAPSHOT_H

#include <cstdint>

#include "../../game_types.h"

struct ProjectileSnapshot {
    uint32_t projectile_id = 0;
    uint16_t zone_id = 0;
    ProjectileType type = ProjectileType::BLUE_FLAME;
    float pos_x = 0;
    float pos_y = 0;
};

#endif  // PROJECTILE_SNAPSHOT_H
