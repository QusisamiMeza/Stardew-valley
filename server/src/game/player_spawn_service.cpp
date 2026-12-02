#include "player_spawn_service.h"

#include <cmath>
#include <optional>
#include <random>
#include <utility>

#include "../game_config.h"
#include "housing/player_wake_service.h"
#include "map/map.h"
#include "persistence/game_save.h"

#include "player.h"
#include "player_registry.h"

bool PlayerSpawnService::add_player(PlayerRegistry& players, const Map& world_map,
                                    std::mt19937& gen, const GameConfig& config,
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
    const uint16_t spawn_zone_id = spawn_zone->id();
    Player new_player = Player(id, name, appearance, spawn_zone_id, spawn, config.player);
    new_player.set_username(std::move(username));
    for (ItemType tool: STARTING_TOOLS) {
        new_player.add_item(tool, 1);
    }
    if (config.data.starting_seeds_per_crop > 0) {
        for (const auto& [type, crop]: config.data.crops) {
            new_player.add_item(crop.seed, config.data.starting_seeds_per_crop);
        }
    }
    new_player.add_item(ItemType::BED, 1);

    std::uniform_int_distribution<uint16_t> gold_dist(0, 100);
    new_player.add_gold(gold_dist(gen));
    players.add(std::move(new_player));
    return true;
}

bool PlayerSpawnService::add_player_from_save(PlayerRegistry& players, const Map& world_map,
                                              const GameConfig& config,
                                              const PlayerWakeService& wake_service, uint32_t id,
                                              const PlayerSave& save) const {
    if (players.contains(id) || players.has_name(save.name)) {
        return false;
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
        const Zone* farm_zone = world_map.farm_zone();
        if (farm_zone != nullptr) {
            target_zone = farm_zone;
            target_pos = wake_service.spawn_point_in(*farm_zone);
        }
    }

    Player player(id, save.name, save.appearance, target_zone->id(), target_pos, config.player);
    player.restore_from_save(save);

    player.set_position(target_pos);
    player.set_zone_id(target_zone->id());
    player.set_portal_latched(true);

    players.add(std::move(player));
    return true;
}
