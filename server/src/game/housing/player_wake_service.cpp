#include "player_wake_service.h"

#include "../farm/bed.h"
#include "../player.h"
#include "../utils/tile_pos.h"
#include "map/entity_spawn.h"
#include "map/map.h"

const Position DEFAULT_SPAWN_POSITION(1.0f, 1.0f);

const Zone* PlayerWakeService::find_house_zone(const Map& world_map) const {
    for (const Zone& zone: world_map.zones()) {
        // cppcheck-suppress useStlAlgorithm
        if (zone.type() == ZoneType::HOUSE) {
            return &zone;
        }
    }
    return nullptr;
}

Position PlayerWakeService::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return DEFAULT_SPAWN_POSITION;
    }
    return Position(spawn->x, spawn->y);
}

void PlayerWakeService::start_new_day(Player& player_ref, const Map& world_map,
                                      const Bed* own_bed) const {
    if (slept_in_bed(player_ref, own_bed)) {
        player_ref.restore_full();
    } else {
        player_ref.restore_half();
    }

    if (own_bed != nullptr) {
        wake_at(player_ref, own_bed->get_zone_id(), own_bed->wake_position());
    } else {
        wake_without_bed(player_ref, world_map);
    }
}

bool PlayerWakeService::slept_in_bed(const Player& player_ref, const Bed* own_bed) const {
    if (own_bed == nullptr || player_ref.is_unconscious()) {
        return false;
    }
    const Position player_pos = player_ref.position();
    const TilePos player_tile(tile_coord(player_pos.x), tile_coord(player_pos.y));
    return own_bed->covers(player_ref.zone_id(), player_tile);
}

void PlayerWakeService::wake_at(Player& player_ref, uint16_t zone_id, Position position) const {
    player_ref.set_zone_id(zone_id);
    player_ref.set_position(position);
    player_ref.set_move_input(MoveInput{0, 0});
    player_ref.set_portal_latched(true);
}

void PlayerWakeService::wake_without_bed(Player& player_ref, const Map& world_map) const {
    const Zone* house_zone = find_house_zone(world_map);
    if (house_zone != nullptr && house_zone->find_entity(EntityKind::SPAWN_POINT) != nullptr) {
        wake_at(player_ref, house_zone->id(), spawn_point_in(*house_zone));
        return;
    }
    const Zone* farm_zone = world_map.farm_zone();
    if (farm_zone != nullptr) {
        wake_at(player_ref, farm_zone->id(), spawn_point_in(*farm_zone));
    }
}
