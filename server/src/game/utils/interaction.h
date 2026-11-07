#ifndef INTERACTION_H
#define INTERACTION_H

#include "../../../../common/map/map.h"

#include "../player.h"
#include "tile_pos.h"

namespace interaction {

// Guarda en tile la celda que tiene enfrente un jugador. Se usa para
// herramientas como la pala, la regadera, el pico o la espada.
bool target_tile(const Zone& zone, const Player& player_ref, TilePos& tile);

}  // namespace interaction

#endif  // INTERACTION_H
