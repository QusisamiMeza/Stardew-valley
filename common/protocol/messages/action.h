#ifndef ACTION_H
#define ACTION_H

#include <cstdint>

#include "../protocol_enums.h"

struct Action {
    ActionType type;
    float target_x;
    float target_y;
    uint32_t target_entity_id;  // id de entidad (jugador para regalo, npc, etc)
    uint8_t item_slot;
};

#endif  // ACTION_H
