#ifndef DUNGEON_CHEST_H
#define DUNGEON_CHEST_H

#include "../utils/tile_pos.h"

struct DungeonChest {
    TilePos position;
    uint16_t gold_reward = 100;
    bool opened = false;
};

#endif  // DUNGEON_CHEST_H
