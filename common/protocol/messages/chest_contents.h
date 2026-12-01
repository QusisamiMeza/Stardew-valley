#ifndef CHEST_CONTENTS_H
#define CHEST_CONTENTS_H

#include <cstdint>
#include <vector>

#include "inventory.h"

struct ChestContents {
    // Zona y coordenadas del cofre (en la casa) y sus items.
    uint16_t zone_id = 0;
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
    std::vector<InventorySlot> slots;
};

#endif
