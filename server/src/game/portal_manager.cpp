#include "portal_manager.h"

#include <algorithm>
#include <vector>

#include "utils/tile_pos.h"

void PortalManager::check_portal(Player& player_ref, const Map& world_map) const {
    const Zone* zone = world_map.find_zone(player_ref.zone_id());
    if (zone == nullptr) {
        return;
    }

    const EntitySpawn* portal = portal_at(*zone, player_ref.position());

    if (portal == nullptr) {
        player_ref.set_portal_latched(false);
        return;
    }

    if (player_ref.is_portal_latched()) {
        return;
    }

    const Zone* destination = world_map.find_zone(portal->target_zone);

    if (destination == nullptr) {
        return;
    }

    player_ref.set_zone_id(destination->id());
    player_ref.set_position(Position(portal->target_x, portal->target_y));
    player_ref.set_portal_latched(true);
}

const EntitySpawn* PortalManager::portal_at(const Zone& zone, Position pos) const {
    const std::vector<EntitySpawn>& entities = zone.entities();
    auto it = std::find_if(entities.begin(), entities.end(), [pos](const EntitySpawn& entity) {
        return entity.kind == EntityKind::PORTAL &&
               tile_coord(entity.x) == tile_coord(pos.x) &&
               tile_coord(entity.y) == tile_coord(pos.y);
    });
    return it != entities.end() ? &*it : nullptr;
}
