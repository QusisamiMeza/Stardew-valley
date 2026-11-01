#ifndef WORLD_SNAPSHOT_H
#define WORLD_SNAPSHOT_H

#include <cstdint>
#include <vector>

#include "dropped_item_snapshot.h"
#include "enemy_snapshot.h"
#include "player_snapshot.h"
#include "projectile_snapshot.h"
#include "tile_crop_snapshot.h"
#include "world_object_snapshot.h"

struct WorldSnapshot {
    uint32_t current_tick{};
    uint16_t game_time_minutes{};
    uint8_t current_day{};
    bool is_day_ending{};

    std::vector<PlayerSnapshot> players;
    std::vector<EnemySnapshot> enemies;
    std::vector<TileCropSnapshot> modified_tiles;
    std::vector<DroppedItemSnapshot> dropped_items;
    std::vector<WorldObjectSnapshot> objects;
    std::vector<ProjectileSnapshot> projectiles;
};

#endif  // WORLD_SNAPSHOT_H
