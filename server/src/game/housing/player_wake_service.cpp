#include "player_wake_service.h"

#include <optional>

#include "../player.h"
#include "../utils/tile_pos.h"
#include "map/entity_spawn.h"
#include "map/map.h"

#include "bed_manager.h"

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

void PlayerWakeService::wake_in_house(Player& player_ref, const Zone& house_zone,
                                      const BedManager& bed_manager,
                                      std::optional<uint16_t> bed_slot) const {
    Position wake_position(5.5f, 3.5f);
    if (bed_slot.has_value()) {
        wake_position = bed_manager.get_wake_position(*bed_slot);
    }

    player_ref.set_zone_id(house_zone.id());
    player_ref.set_position(wake_position);
    player_ref.set_move_input(MoveInput{0, 0});
    player_ref.set_portal_latched(true);
}

void PlayerWakeService::start_new_day(Player& player_ref, const Zone* house_zone,
                                      const BedManager& bed_manager) const {
    restore_vitality(player_ref, house_zone, bed_manager);

    if (house_zone != nullptr) {
        const std::optional<uint16_t> bed_slot = player_ref.get_bed_slot();
        wake_in_house(player_ref, *house_zone, bed_manager, bed_slot);
    }
}

bool PlayerWakeService::slept_in_bed(const Player& player_ref, const Zone* house_zone,
                                     const BedManager& bed_manager) const {
    if (player_ref.is_unconscious()) {
        return false;
    }
    if (house_zone == nullptr || player_ref.zone_id() != house_zone->id()) {
        return false;
    }
    const std::optional<uint16_t> bed_slot = player_ref.get_bed_slot();
    if (!bed_slot.has_value()) {
        return false;
    }
    const Position player_pos = player_ref.position();
    const TilePos player_tile(tile_coord(player_pos.x), tile_coord(player_pos.y));
    return player_tile == bed_manager.get_bed_tile(*bed_slot);
}

void PlayerWakeService::restore_vitality(Player& player_ref, const Zone* house_zone,
                                         const BedManager& bed_manager) const {
    if (slept_in_bed(player_ref, house_zone, bed_manager)) {
        player_ref.restore_full();
    } else {
        player_ref.restore_half();
    }
}
