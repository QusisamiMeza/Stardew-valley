#include "trap_manager.h"

#include <algorithm>
#include <random>
#include <unordered_map>
#include <utility>

#include "../../config/combat_config.h"
#include "../player.h"
#include "../utils/interaction.h"
#include "map/entity_spawn.h"
#include "map/trap_rules.h"

#include "enemy_manager.h"
#include "player_damage_manager.h"

namespace {
// La direccion sale del desplazamiento que da TrapRules::flame_target, asi los labels con
// direccion viven en un solo lugar.
Direction direction_from_delta(int dx, int dy) {
    if (dy < 0) {
        return Direction::UP;
    }
    if (dy > 0) {
        return Direction::DOWN;
    }
    if (dx < 0) {
        return Direction::LEFT;
    }
    if (dx > 0) {
        return Direction::RIGHT;
    }
    return Direction::NONE;
}
}  // namespace

TrapManager::TrapManager(): traps(), next_trap_id(1) {}

void TrapManager::load_from_zone(const Map& map, const Zone& zone, uint8_t room_level,
                                 const CombatConfig& config, std::mt19937& gen) {
    traps.clear();
    next_trap_id = 1;

    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    const TrapRules trap_rules(map, zone);
    std::set<TilePos> used_trap_origins;

    for (const auto& entity: zone.entities()) {
        if (entity.kind != EntityKind::TRAP) {
            continue;
        }
        const TilePos pos{tile_coord(entity.x), tile_coord(entity.y)};
        if (used_trap_origins.contains(pos)) {
            continue;
        }
        if (entity.label == TRAP_SPIKES_LABEL) {
            if (!zone.in_bounds(pos.x, pos.y) || zone.is_solid_at(pos.x, pos.y) ||
                trap_rules.is_reserved(pos.x, pos.y)) {
                continue;
            }
            used_trap_origins.insert(pos);
            Trap trap(next_trap_id++, TrapType::SPIKES, pos, Direction::NONE);
            trap.time_left = generate_initial_delay(gen, config);
            traps.push_back(trap);
        } else if (const auto target = trap_rules.flame_target(pos.x, pos.y, entity.label);
                   target.has_value()) {
            if (!zone.in_bounds(pos.x, pos.y) || !zone.has_tile_at(pos.x, pos.y, TileLayer::WALL) ||
                !trap_rules.is_valid_flame_target(target->first, target->second)) {
                continue;
            }
            const TilePos damage_tile{static_cast<uint16_t>(target->first),
                                      static_cast<uint16_t>(target->second)};
            const Direction facing = direction_from_delta(target->first - static_cast<int>(pos.x),
                                                          target->second - static_cast<int>(pos.y));
            used_trap_origins.insert(pos);
            Trap trap(next_trap_id++, TrapType::FLAMETHROWER, damage_tile, facing);
            trap.time_left = generate_initial_delay(gen, config);
            traps.push_back(trap);
        }
    }
}

void TrapManager::reset(const CombatConfig& config, std::mt19937& gen) {
    for (auto& trap: traps) {
        trap.active = false;
        trap.time_left = generate_initial_delay(gen, config);
        trap.player_cooldowns.clear();
    }
}

void TrapManager::advance(float delta_time, uint16_t zone_id, PlayerRegistry& players,
                          const CombatConfig& config, PlayerDamageManager& damage_manager,
                          EnemyManager& enemies) {
    for (auto& trap: traps) {
        trap.time_left -= delta_time;

        if (trap.time_left <= 0.0f) {
            trap.active = !trap.active;
            trap.time_left +=
                    trap.active ? config.trap_active_duration : config.trap_inactive_duration;
            if (!trap.active) {
                trap.player_cooldowns.clear();
            }
        }

        if (!trap.active) {
            continue;
        }

        std::unordered_map<uint32_t, float> surviving_cooldowns;
        for (auto& [player_id, cooldown]: trap.player_cooldowns) {
            cooldown -= delta_time;
            if (cooldown > 0.0f) {
                surviving_cooldowns[player_id] = cooldown;
            }
        }
        trap.player_cooldowns = std::move(surviving_cooldowns);

        for (auto& [player_id, player]: players.all()) {
            if (player.zone_id() != zone_id || player.is_unconscious()) {
                continue;
            }
            if (!interaction::touches_tile(player.get_body(), trap.tile)) {
                continue;
            }
            if (!trap.player_cooldowns.contains(player_id)) {
                damage_manager.damage_player(player, config.trap_damage, enemies);
                trap.player_cooldowns[player_id] = config.trap_damage_interval;
            }
        }
    }
}

bool TrapManager::has_trap_at(TilePos tile) const {
    // cppcheck-suppress useStlAlgorithm
    for (const auto& trap: traps) {
        if (trap.tile == tile) {
            return true;
        }
    }
    return false;
}

const std::vector<Trap>& TrapManager::get_traps() const { return traps; }

float TrapManager::generate_initial_delay(std::mt19937& gen, const CombatConfig& config) {
    std::uniform_real_distribution<float> dist(0.0f, config.trap_inactive_duration);
    return dist(gen);
}
