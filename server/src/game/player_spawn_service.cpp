#include "player_spawn_service.h"

#include <cmath>
#include <optional>
#include <utility>

#include "../game_config.h"
#include "farm/crop.h"
#include "housing/bed_manager.h"
#include "housing/player_wake_service.h"
#include "map/map.h"
#include "persistence/game_save.h"
#include "utils/rng.h"

#include "player.h"
#include "player_registry.h"

namespace {

const uint8_t STARTING_SEEDS_PER_CROP = 5;

}  // namespace

bool PlayerSpawnService::add_player(PlayerRegistry& players, const Map& world_map,
                                    BedManager& bed_manager, Rng& rng, const GameConfig& config,
                                    const PlayerWakeService& wake_service, uint32_t id,
                                    const std::string& name, PlayerAppearance appearance,
                                    std::string username) const {
    if (players.contains(id)) {
        return false;
    }

    const Zone* spawn_zone = world_map.farm_zone();
    if (spawn_zone == nullptr) {
        return false;
    }

    const Position spawn = wake_service.spawn_point_in(*spawn_zone);
    const std::optional<uint16_t> bed_slot = bed_manager.assign_bed(name);
    const uint16_t spawn_zone_id = spawn_zone->id();
    Player new_player = Player(id, name, appearance, spawn_zone_id, spawn, config.player);
    new_player.set_bed_slot(bed_slot);
    new_player.set_username(std::move(username));
    for (ItemType tool: STARTING_TOOLS) {
        new_player.add_item(tool, 1);
    }
    for (const CropData& crop: all_crops()) {
        new_player.add_item(crop.seed, STARTING_SEEDS_PER_CROP);
    }

    new_player.add_gold(rng.roll(101));
    players.add(std::move(new_player));
    return true;
}

bool PlayerSpawnService::add_player_from_save(PlayerRegistry& players, const Map& world_map,
                                              BedManager& bed_manager, const GameConfig& config,
                                              const PlayerWakeService& wake_service, uint32_t id,
                                              const PlayerSave& save) const {
    if (players.contains(id) || players.has_name(save.name)) {
        return false;
    }

    std::optional<uint16_t> bed_slot = save.bed_slot;
    if (bed_slot.has_value()) {
        bed_manager.register_bed_assignment(*bed_slot, save.name);
    } else {
        bed_slot = bed_manager.assign_bed(save.name);
    }

    const Zone* target_zone = world_map.find_zone(save.zone_id);
    Position target_pos(save.pos_x, save.pos_y);

    if (target_zone == nullptr) {
        target_zone = world_map.farm_zone();
        if (target_zone == nullptr) {
            return false;
        }
        target_pos = wake_service.spawn_point_in(*target_zone);
    }

    bool pos_invalid = !target_zone->contains(target_pos.x, target_pos.y);
    if (!pos_invalid) {
        const auto tile_x = static_cast<uint16_t>(std::floor(target_pos.x));
        const auto tile_y = static_cast<uint16_t>(std::floor(target_pos.y));
        pos_invalid = target_zone->is_solid_at(tile_x, tile_y);
    }

    if (pos_invalid) {
        if (target_zone->type() == ZoneType::HOUSE) {
            if (bed_slot.has_value()) {
                target_pos = bed_manager.get_wake_position(*bed_slot);
            }
        } else {
            const Zone* farm_zone = world_map.farm_zone();
            if (farm_zone != nullptr) {
                target_zone = farm_zone;
                target_pos = wake_service.spawn_point_in(*farm_zone);
            }
        }
    }

    Player player(id, save.name, save.appearance, target_zone->id(), target_pos, config.player);
    player.restore_from_save(save);
    player.set_bed_slot(bed_slot);

    const bool was_unconscious = player.is_unconscious();
    if (was_unconscious) {
        player.restore_half();
    }

    const Zone* house_zone = was_unconscious ? wake_service.find_house_zone(world_map) : nullptr;
    if (house_zone != nullptr) {
        wake_service.wake_in_house(player, *house_zone, bed_manager, bed_slot);
    } else {
        player.set_position(target_pos);
        player.set_zone_id(target_zone->id());
        player.set_portal_latched(true);
    }

    players.add(std::move(player));
    return true;
}
