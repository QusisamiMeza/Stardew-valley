#ifndef MINERAL_DATA_H
#define MINERAL_DATA_H

#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"

// Resultado devuelto al picar una roca.
struct MineResult {
    bool rock_destroyed = false;
    ItemType dropped_item = ItemType::NONE;
    uint32_t quantity = 0;
    bool triggered_orc_ambush = false;
};

#endif  // MINERAL_DATA_H
