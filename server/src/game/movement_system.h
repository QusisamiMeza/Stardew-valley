#ifndef MOVEMENT_SYSTEM_H
#define MOVEMENT_SYSTEM_H

#include "../../../common/map/map.h"
#include "utils/body.h"
#include "utils/position.h"

#include "player_registry.h"

class Farm;

// Resuelve el movimiento por eje y las colisiones. No guarda estado ni
// referencias: recibe siempre el mapa/registro por parametro.
class MovementSystem {
public:
    void move_player(const Zone& zone, Player& player_ref, Position target,
                     const PlayerRegistry& registry, const Farm* farm = nullptr) const;

    bool can_stand_at(const Zone& zone, const Player& player_ref, Position feet,
                      const PlayerRegistry& registry, const Farm* farm = nullptr) const;

    bool overlaps_blocked_tile(const Zone& zone, const Body& body,
                               const Farm* farm = nullptr) const;

    bool is_blocked_at(const Zone& zone, float x, float y, const Farm* farm = nullptr) const;

    bool hits_another_player(const Player& to_move, const Body& candidate,
                             const PlayerRegistry& registry) const;
};

#endif  // MOVEMENT_SYSTEM_H
