#ifndef DUNGEON_CHEST_H
#define DUNGEON_CHEST_H

#include "../utils/tile_pos.h"

#define CHEST_GOLD_MIN 10
#define CHEST_GOLD_MAX 30

struct DungeonChest {
    TilePos position;
    uint16_t gold_reward = 0;
    bool opened = false;
};

#endif  // DUNGEON_CHEST_H
