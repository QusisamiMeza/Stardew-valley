#ifndef WORLD_SNAPSHOT_H
#define WORLD_SNAPSHOT_H

#include <cstdint>
#include <vector>

#include "animal_snapshot.h"
#include "dropped_item_snapshot.h"
#include "enemy_snapshot.h"
#include "mineral_snapshot.h"
#include "player_snapshot.h"
#include "projectile_snapshot.h"
#include "tile_crop_snapshot.h"
#include "trap_snapshot.h"
#include "world_object_snapshot.h"

struct WorldSnapshot {
    uint32_t current_tick = 0;
    uint16_t game_time_minutes = 0;
    uint8_t current_day = 0;
    bool is_day_ending = false;

    std::vector<PlayerSnapshot> players;
    std::vector<EnemySnapshot> enemies;
    std::vector<AnimalSnapshot> animals;
    std::vector<TileCropSnapshot> modified_tiles;
    std::vector<DroppedItemSnapshot> dropped_items;
    std::vector<WorldObjectSnapshot> objects;
    std::vector<ProjectileSnapshot> projectiles;
    std::vector<MineralSnapshot> minerals;
    std::vector<TrapSnapshot> traps;
};

#endif  // WORLD_SNAPSHOT_H
