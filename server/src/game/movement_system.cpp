#include "movement_system.h"

#include "utils/tile_pos.h"

void MovementSystem::move_player(const Zone& zone, Player& player_ref, Position target,
                                 const PlayerRegistry& registry) const {

    player_ref.refresh_facing();

    Position current = player_ref.position();

    // Se prueba eje por eje: aunque X no entre, se prueba Y sobre la X que
    // quedo, y asi contra un obstaculo el jugador desliza en vez de trabarse.
    if (can_stand_at(zone, player_ref, Position(target.x, current.y), registry)) {
        current.x = target.x;
    }

    if (can_stand_at(zone, player_ref, Position(current.x, target.y), registry)) {
        current.y = target.y;
    }

    player_ref.set_position(current);
}

bool MovementSystem::can_stand_at(const Zone& zone, const Player& player_ref, Position feet,
                                  const PlayerRegistry& registry) const {
    if (zone.is_solid_at(tile_coord(feet.x), tile_coord(feet.y))) {
        return false;
    }

    Body candidate = player_ref.get_body();
    candidate.pos = feet;
    return !hits_another_player(player_ref, candidate, registry);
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
