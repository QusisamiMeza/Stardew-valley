#ifndef ANIMAL_SYSTEM_H
#define ANIMAL_SYSTEM_H

#include <cstdint>

#include "../../../../common/map/map.h"
#include "../game_event_log.h"
#include "../player.h"
#include "../utils/tile_pos.h"

#include "farm.h"

// Recoleccion de productos de los animales. Sin estado: recibe la Farm, el
// jugador, la zona y el costo de energia por parametro.
class AnimalSystem {
public:
    // Recolecta del animal de UNA celda
    bool collect_one(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                     uint16_t energy_cost, GameEventLog& events) const;
};

#endif  // ANIMAL_SYSTEM_H
