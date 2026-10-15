#ifndef PLAYER_SNAPSHOT_H
#define PLAYER_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct PlayerSnapshot {
    uint32_t player_id;
    float pos_x;
    float pos_y;
    uint8_t health_percent;
    uint8_t energy_percent;
    Direction direction;
    uint8_t current_action;
    uint8_t equipped_item_id;
    // El inventario queda fuera de este snapshot: es estado por jugador y creo que seria mejor enviarlo aparte, ya que 
    // solo le importa al dueño del mismo y complicaria las cosas en el handler.
};

#endif // PLAYER_SNAPSHOT_H
