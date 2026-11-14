#include "movement_system.h"

#include "farm/farm.h"
#include "utils/tile_pos.h"

void MovementSystem::move_player(const Zone& zone, Player& player_ref, Position target,
                                 const PlayerRegistry& registry, const Farm* farm) const {

    player_ref.refresh_facing();

    Position current = player_ref.position();

    // Se prueba eje por eje: aunque X no entre, se prueba Y sobre la X que
    // quedo, y asi contra un obstaculo el jugador desliza en vez de trabarse.
    if (can_stand_at(zone, player_ref, Position(target.x, current.y), registry, farm)) {
        current.x = target.x;
    }

    if (can_stand_at(zone, player_ref, Position(current.x, target.y), registry, farm)) {
        current.y = target.y;
    }

    player_ref.set_position(current);
}

bool MovementSystem::can_stand_at(const Zone& zone, const Player& player_ref, Position feet,
                                  const PlayerRegistry& registry, const Farm* farm) const {
    Body candidate = player_ref.get_body();
    candidate.pos = feet;

    if (overlaps_blocked_tile(zone, candidate, farm)) {
        return false;
    }
    return !hits_another_player(player_ref, candidate, registry);
}

// Revisa si la hitbox del cuerpo toca alguna celda bloqueada.
bool MovementSystem::overlaps_blocked_tile(const Zone& zone, const Body& body,
                                           const Farm* farm) const {
    const float edge_epsilon =
            1e-4f;  // Margen chico para que un borde que cae entre 2 celdas no bloquee.

    const float left = body.pos.x - body.footprint.half_width;  // Borde izquierdo hitbox
    const float right =
            body.pos.x + body.footprint.half_width - edge_epsilon;  // Borde derecho hitbox
    const float top = body.pos.y - body.footprint.depth;            // Borde de arriba hitbox
    const float bottom = body.pos.y - edge_epsilon;                 // Borde de abajo hitbox

    return is_blocked_at(zone, left, top, farm) || is_blocked_at(zone, right, top, farm) ||
           is_blocked_at(zone, left, bottom, farm) || is_blocked_at(zone, right, bottom, farm);
}

bool MovementSystem::is_blocked_at(const Zone& zone, float x, float y, const Farm* farm) const {
    const uint16_t tile_x = tile_coord(x);
    const uint16_t tile_y = tile_coord(y);
    if (zone.is_solid_at(tile_x, tile_y) || zone.is_occupied_at(tile_x, tile_y)) {
        return true;
    }
    if (farm != nullptr) {
        return farm->has_animal_at(zone.id(), TilePos(tile_x, tile_y));
    }
    return false;
}

bool MovementSystem::hits_another_player(const Player& to_move, const Body& candidate,
                                         const PlayerRegistry& registry) const {
    for (const auto& [id, other]: registry.all()) {
        if (other == to_move) {
            continue;
        }
        if (candidate.collides_with(other.get_body())) {
            return true;
        }
    }
    return false;
}
