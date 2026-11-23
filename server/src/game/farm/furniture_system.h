#ifndef FURNITURE_SYSTEM_H
#define FURNITURE_SYSTEM_H

#include <cstdint>

#include "../../../../common/map/map.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/tile_pos.h"

#include "farm.h"

// Coloca decoraciones compradas a Robin. Sin estado, como ChestSystem: recibe
// la Farm, el jugador y la zona por parametro y valida todo antes de consumir
// el item. Los muebles van en la casa o en la granja y no son obstaculos.
class FurnitureSystem {
public:
    bool place(Farm& farm, Player& player_ref, const PlayerRegistry& players, const Zone& zone,
               TilePos tile, ItemType furniture, uint16_t energy_cost) const;
};

#endif  // FURNITURE_SYSTEM_H
