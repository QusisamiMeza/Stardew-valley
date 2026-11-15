#ifndef MOVEMENT_SYSTEM_H
#define MOVEMENT_SYSTEM_H

#include <utility>
#include <vector>

#include "../../../common/map/map.h"
#include "utils/body.h"
#include "utils/position.h"

#include "player_registry.h"

class Farm;

// Resuelve el movimiento por eje y las colisiones. No guarda estado ni
// referencias: recibe siempre el mapa/registro por parametro.
class MovementSystem {
public:
    void move(const Zone& zone, Player& player_ref, Position target,
                     const PlayerRegistry& registry, const Farm* farm = nullptr, const std::vector<const Body*>& obstacles)) const;

    bool can_stand_at(const Zone& zone, const Player& player_ref, Position feet,
                      const PlayerRegistry& registry, const Farm* farm = nullptr, ) const;
    void move(const Zone& zone, Body& moving, Position target,
              const std::vector<const Body*>& obstacles) const;

    bool can_stand_at(const Zone& zone, const Body& moving, Position feet,
                      const std::vector<const Body*>& obstacles) const;

    bool overlaps_blocked_tile(const Zone& zone, const Body& body,
                               const Farm* farm = nullptr) const;

    bool is_blocked_at(const Zone& zone, float x, float y, const Farm* farm = nullptr) const;

    bool hits_another_body(const Body& to_move, const Body& candidate,
                           const std::vector<const Body*>& obstacles) const;
};

#endif  // MOVEMENT_SYSTEM_H
