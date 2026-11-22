#include "trap_manager.h"

#include <algorithm>
#include <random>
#include <unordered_map>
#include <utility>

#include "../../config/combat_config.h"
#include "../player.h"
#include "../utils/interaction.h"

#include "enemy_manager.h"
#include "player_damage_manager.h"

TrapManager::TrapManager(): traps(), next_trap_id(1) {}

void TrapManager::spawn(const Zone& zone, uint8_t room_level, const std::set<TilePos>& reserved,
                        const std::vector<TilePos>& walkable_candidates, const CombatConfig& config,
                        std::mt19937& gen) {
    traps.clear();
    next_trap_id = 1;

    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    spawn_spikes(zone, walkable_candidates, config, gen);
    spawn_flamethrowers(zone, reserved, config, gen);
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

bool TrapManager::is_adjacent_to_portal(const Zone& zone, TilePos tile) const {
    // cppcheck-suppress useStlAlgorithm
    for (const auto& entity: zone.entities()) {
        if (entity.kind == EntityKind::PORTAL) {
            const int dx = std::abs(static_cast<int>(tile.x) - static_cast<int>(entity.x));
            const int dy = std::abs(static_cast<int>(tile.y) - static_cast<int>(entity.y));
            if (dx + dy <= 1) {
                return true;
            }
        }
    }
    return false;
}

std::vector<FlameSetup> TrapManager::collect_flamethrower_damage_tiles(
        const Zone& zone, const std::set<TilePos>& reserved) const {
    std::vector<FlameSetup> candidates;

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (!zone.is_solid_at(x, y)) {
                continue;
            }

            if (y + 1 < zone.height() && !zone.is_solid_at(x, y + 1)) {
                candidates.push_back({TilePos{x, static_cast<uint16_t>(y + 1)}, Direction::DOWN});
            }

            if (y > 0 && !zone.is_solid_at(x, y - 1)) {
                candidates.push_back({TilePos{x, static_cast<uint16_t>(y - 1)}, Direction::UP});
            }

            if (x + 1 < zone.width() && !zone.is_solid_at(x + 1, y)) {
                candidates.push_back({TilePos{static_cast<uint16_t>(x + 1), y}, Direction::RIGHT});
            }

            if (x > 0 && !zone.is_solid_at(x - 1, y)) {
                candidates.push_back({TilePos{static_cast<uint16_t>(x - 1), y}, Direction::LEFT});
            }
        }
    }

    std::vector<FlameSetup> filtered;
    for (const auto& setup: candidates) {
        if (reserved.contains(setup.damage_tile)) {
            continue;
        }
        if (is_adjacent_to_portal(zone, setup.damage_tile)) {
            continue;
        }
        if (has_trap_at(setup.damage_tile)) {
            continue;
        }
        filtered.push_back(setup);
    }

    return filtered;
}

float TrapManager::generate_initial_delay(std::mt19937& gen, const CombatConfig& config) {
    std::uniform_real_distribution<float> dist(0.0f, config.trap_inactive_duration);
    return dist(gen);
}

void TrapManager::spawn_spikes(const Zone& zone, const std::vector<TilePos>& walkable_candidates,
                               const CombatConfig& config, std::mt19937& gen) {
    std::vector<TilePos> candidates;
    for (const auto& pos: walkable_candidates) {
        if (!is_adjacent_to_portal(zone, pos)) {
            // cppcheck-suppress useStlAlgorithm
            candidates.push_back(pos);
        }
    }

    std::shuffle(candidates.begin(), candidates.end(), gen);

    std::uniform_int_distribution<std::size_t> count_dist(config.min_spikes_per_room,
                                                          config.max_spikes_per_room);
    const std::size_t count = std::min(count_dist(gen), candidates.size());

    for (std::size_t i = 0; i < count; ++i) {
        Trap trap(next_trap_id++, TrapType::SPIKES, candidates[i], Direction::NONE);
        trap.time_left = generate_initial_delay(gen, config);
        traps.push_back(trap);
    }
}

void TrapManager::spawn_flamethrowers(const Zone& zone, const std::set<TilePos>& reserved,
                                      const CombatConfig& config, std::mt19937& gen) {
    std::vector<FlameSetup> candidates = collect_flamethrower_damage_tiles(zone, reserved);

    std::shuffle(candidates.begin(), candidates.end(), gen);
    std::uniform_int_distribution<std::size_t> count_dist(config.min_flamethrowers_per_room,
                                                          config.max_flamethrowers_per_room);
    const std::size_t count = count_dist(gen);

    std::size_t placed = 0;
    for (std::size_t i = 0; i < candidates.size() && placed < count; ++i) {
        if (has_trap_at(candidates[i].damage_tile)) {
            continue;
        }
        ++placed;
        Trap trap(next_trap_id++, TrapType::FLAMETHROWER, candidates[i].damage_tile,
                  candidates[i].facing);
        trap.time_left = generate_initial_delay(gen, config);
        traps.push_back(trap);
    }
}
