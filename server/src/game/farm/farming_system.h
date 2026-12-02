#ifndef FARMING_SYSTEM_H
#define FARMING_SYSTEM_H

#include <cstdint>
#include <random>

#include "../../../../common/map/map.h"
#include "../game_event_log.h"
#include "../player.h"
#include "../utils/tile_pos.h"

#include "crop.h"
#include "farm.h"

// Operaciones de arado, riego y plantado. Sin estado: reciben la Farm, el
// jugador, la zona y el costo de energia por parametro.
class FarmingSystem {
public:
    void till(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile, uint16_t energy_cost,
              GameEventLog& events) const;

    void water(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile, uint16_t energy_cost,
               uint16_t elapsed_minutes, GameEventLog& events) const;

    void plant(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile, CropType crop,
               uint16_t energy_cost, uint16_t elapsed_minutes) const;

    // gen para el factor de suerte de la calidad del producto cosechado.
    void harvest(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                 uint16_t energy_cost, std::mt19937& gen, GameEventLog& events) const;
};

#endif  // FARMING_SYSTEM_H
