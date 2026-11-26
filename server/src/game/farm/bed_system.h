#ifndef BED_SYSTEM_H
#define BED_SYSTEM_H

#include <cstdint>

#include "../../../../common/map/map.h"
#include "../player.h"
#include "../utils/tile_pos.h"

#include "farm.h"

// Coloca la cama que cada jugador trae en el inventario.
// Recibe la Farm, el jugador y la zona por parametro y valida todo
// antes de consumir el item.
//
// La cama va solo en la casa y la celda elegida es su esquina superior
// izquierda.
class BedSystem {
public:
    bool place(Farm& farm, Player& player_ref, const Zone& zone, TilePos origin,
               uint16_t energy_cost) const;
};

#endif  // BED_SYSTEM_H
