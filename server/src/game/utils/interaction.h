#ifndef INTERACTION_H
#define INTERACTION_H

#include <optional>

#include "../../../../common/map/map.h"
#include "../player.h"

#include "tile_pos.h"

namespace interaction {

// La celda sobre la que el cliente pidio actuar, validada.
std::optional<TilePos> requested_tile(const Zone& zone, const Player& player_ref, float x, float y,
                                      float reach);

// Hacia donde le queda esa celda al jugador, por eje dominante.
std::optional<Direction> facing_towards(Position from, TilePos tile);

// Si esa celda esta al alcance del jugador.
bool is_in_reach(const Player& player_ref, TilePos tile, float reach);

// Si la hitbox del cuerpo se superpone con la celda. Tocar el borde no cuenta.
bool touches_tile(const Body& body, TilePos tile);

}  // namespace interaction

#endif  // INTERACTION_H
