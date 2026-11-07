#ifndef PORTAL_MANAGER_H
#define PORTAL_MANAGER_H

#include "../../../common/map/map.h"

#include "player.h"

// Detecta y aplica transiciones por portal. Sin estado: el mapa y la zona se
// pasan por parametro en cada llamada.
class PortalManager {
public:
    void check_portal(Player& player_ref, const Map& world_map) const;

    const EntitySpawn* portal_at(const Zone& zone, Position pos) const;
};

#endif  // PORTAL_MANAGER_H
