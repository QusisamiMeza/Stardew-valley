#include "room.h"

#include <algorithm>
#include <random>
#include <utility>

Room::Room(uint16_t zone_id, uint8_t room_level, const CombatConfig& config):
        zone_id(zone_id), room_level(room_level), gen(std::random_device{}()), config(config) {}

uint16_t Room::get_zone_id() const { return zone_id; }

uint8_t Room::get_level() const { return room_level; }

void Room::load_editor_hints(const Map& map, const Zone& zone) {
    load_spawn_hints_from_zone(zone);
    load_chests_from_zone(zone);
    traps.load_from_zone(map, zone, room_level, config, gen);
}

void Room::load_spawn_hints_from_zone(const Zone& zone) {
    enemy_spawn_hints.clear();
    for (const auto& entity: zone.entities()) {
        const TilePos pos{tile_coord(entity.x), tile_coord(entity.y)};
        if (entity.label == ENEMY_SPAWN_LABEL || entity.kind == EntityKind::SPAWN_POINT) {
            enemy_spawn_hints.push_back(pos);
        }
    }
}

void Room::load_chests_from_zone(const Zone& zone) {
    chests.clear();
    for (const auto& entity: zone.entities()) {
        const TilePos pos{static_cast<uint16_t>(entity.x), static_cast<uint16_t>(entity.y)};
        if (entity.label == "chest") {
            chests.push_back(DungeonChest{pos, random_chest_gold_reward(), false});
        }
    }
}

uint16_t Room::random_chest_gold_reward() {
    std::uniform_int_distribution<uint16_t> base_gold(CHEST_GOLD_MIN, CHEST_GOLD_MAX);
    const uint16_t level_multiplier = std::max<uint16_t>(room_level, 1);
    return base_gold(gen) * level_multiplier;
}

bool Room::is_tile_occupied(const Zone& zone, TilePos tile) const {
    // cppcheck-suppress useStlAlgorithm
    for (const auto& rock: minerals.get_rocks()) {
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return true;
        }
    }

    if (zone.is_occupied_at(tile.x, tile.y) ||
        zone.find_entity_at(EntityKind::PORTAL, tile.x, tile.y) != nullptr) {
        return true;
    }

    if (enemies.has_enemy_at(tile) || traps.has_trap_at(tile)) {
        return true;
    }

    return false;
}

std::vector<TilePos> Room::collect_unoccupied_walkable_tiles(
        const Zone& zone, const std::set<TilePos>& reserved) const {
    std::vector<TilePos> candidates;

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            const TilePos pos{x, y};
            if (reserved.contains(pos)) {
                continue;
            }
            if (!zone.is_solid_at(x, y) && !is_tile_occupied(zone, pos)) {
                candidates.push_back(pos);
            }
        }
    }

    return candidates;
}

std::vector<TilePos> Room::collect_enemy_spawn_tiles(const Zone& zone) const {
    if (!enemy_spawn_hints.empty()) {
        std::vector<TilePos> valid_hints;
        for (const TilePos& pos: enemy_spawn_hints) {
            if (!zone.is_solid_at(pos.x, pos.y) && !is_tile_occupied(zone, pos)) {
                // cppcheck-suppress useStlAlgorithm
                valid_hints.push_back(pos);
            }
        }
        if (!valid_hints.empty()) {
            return valid_hints;
        }
    }
    return collect_unoccupied_walkable_tiles(zone, {});
}

std::vector<TilePos> Room::collect_free_tiles_around(const Zone& zone, TilePos center,
                                                     std::size_t needed) const {
    std::vector<TilePos> spots;

    for (int r = 0; r <= 2; ++r) {
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (std::abs(dx) != r && std::abs(dy) != r) {
                    continue;
                }

                const int nx = static_cast<int>(center.x) + dx;
                const int ny = static_cast<int>(center.y) + dy;
                if (nx < 0 || ny < 0) {
                    continue;
                }

                const TilePos pos{static_cast<uint16_t>(nx), static_cast<uint16_t>(ny)};
                if (zone.is_solid_at(pos.x, pos.y) || is_tile_occupied(zone, pos)) {
                    continue;
                }

                spots.push_back(pos);
                if (spots.size() == needed) {
                    return spots;
                }
            }
        }
    }
    return spots;
}

void Room::spawn_minerals(Zone& zone, const MineralCatalog& catalog, uint8_t count,
                          const std::set<TilePos>& reserved) {
    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    clear_minerals(zone);
    std::vector<TilePos> candidates = collect_unoccupied_walkable_tiles(zone, reserved);
    minerals.spawn(zone, room_level, catalog, count, std::move(candidates), gen);
}

DungeonChest* Room::find_chest_at(TilePos tile) {
    for (auto& chest: chests) {
        // cppcheck-suppress useStlAlgorithm
        if (chest.position == tile) {
            return &chest;
        }
    }
    return nullptr;
}

bool Room::hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                    GameEventLog& events, uint16_t energy_cost) {
    const RockHitResult result =
            minerals.hit(player, zone, tile, catalog, gen, events, energy_cost);

    if (result.hit_occurred && result.orc_ambush_tile.has_value()) {
        enemies.spawn_group(zone, EnemyType::ORC, *result.orc_ambush_tile,
                            enemies.allocate_group_id(), room_level, config, gen,
                            [this, &zone](TilePos center, std::size_t needed) {
                                return collect_free_tiles_around(zone, center, needed);
                            });
    }

    return result.hit_occurred;
}

HitEnemyResult Room::hit_enemy(Player& player, TilePos tile, uint16_t energy_cost) {
    return enemies.hit_enemy(player, tile, energy_cost, gen);
}

bool Room::open_chest(Player& player, TilePos tile) {
    DungeonChest* chest = find_chest_at(tile);
    if (chest == nullptr || chest->opened) {
        return false;
    }

    chest->opened = true;
    player.add_gold(chest->gold_reward);
    return true;
}

void Room::clear_minerals(Zone& zone) { minerals.clear(zone); }

void Room::spawn_enemies(const Zone& zone) {
    enemies.clear_enemies_and_reset_ids();
    projectiles.clear_projectiles_and_reset_ids();

    const std::vector<TilePos> candidates = collect_enemy_spawn_tiles(zone);
    enemies.spawn_enemies(zone, room_level, candidates, config, gen,
                          [this, &zone](TilePos center, std::size_t needed) {
                              return collect_free_tiles_around(zone, center, needed);
                          });
}

Enemy* Room::place_enemy(const Zone& zone, EnemyType type, TilePos tile) {
    return enemies.place_enemy(zone, type, tile, room_level, config);
}

void Room::collect_enemy_bodies(std::vector<const Body*>& out) const {
    enemies.collect_enemy_bodies(out);
}

void Room::advance_simulation(float delta_time, const Zone& zone, PlayerRegistry& players,
                              const std::vector<const Body*>& obstacles,
                              const MovementSystem& movement) {
    enemies.advance_enemies(delta_time, zone, players, obstacles, movement, projectiles,
                            damage_manager, gen);
    projectiles.advance(delta_time, zone, players, movement, damage_manager, enemies);
    traps.advance(delta_time, zone_id, players, config, damage_manager, enemies);
}

void Room::reset_room_contents(Zone& zone, const MineralCatalog& catalog, uint8_t mineral_count,
                               const std::set<TilePos>& reserved) {
    enemies.clear_enemies_and_reset_ids();
    damage_manager.clear();
    minerals.clear(zone);
    traps.reset(config, gen);
    spawn_minerals(zone, catalog, mineral_count, reserved);
    spawn_enemies(zone);
}

void Room::append_entities_to_snapshot(WorldSnapshot& out) const {
    for (std::size_t index = 0; index < enemies.get_enemies().size(); ++index) {
        const auto& enemy = enemies.get_enemies()[index];
        if (enemy != nullptr) {
            out.enemies.push_back(enemy->to_snapshot());
        }
    }

    for (std::size_t index = 0; index < projectiles.get_projectiles().size(); ++index) {
        out.projectiles.push_back(projectiles.get_projectiles()[index].to_snapshot());
    }

    for (std::size_t index = 0; index < minerals.get_rocks().size(); ++index) {
        const MineralRock& rock = minerals.get_rocks()[index];
        if (!rock.is_destroyed()) {
            out.minerals.push_back(rock.to_snapshot(zone_id));
        }
    }

    for (std::size_t index = 0; index < traps.get_traps().size(); ++index) {
        const Trap& trap = traps.get_traps()[index];
        const float phase_total =
                trap.active ? config.trap_active_duration : config.trap_inactive_duration;
        out.traps.push_back(trap.to_snapshot(zone_id, phase_total));
    }
}

bool Room::contains_skull_enemy() const { return enemies.contains_skull_enemy(); }

bool Room::player_received_damage(uint32_t player_id) const {
    return damage_manager.player_received_damage(player_id);
}

void Room::clear_player_damage_record(uint32_t player_id) {
    damage_manager.clear_player_damage_record(player_id);
}

const std::vector<MineralRock>& Room::get_rocks() const { return minerals.get_rocks(); }

const std::vector<std::unique_ptr<Enemy>>& Room::get_enemies() const {
    return enemies.get_enemies();
}

const std::vector<TilePos>& Room::get_enemy_spawn_hints() const { return enemy_spawn_hints; }

const std::vector<DungeonChest>& Room::get_chests() const { return chests; }

const std::vector<Projectile>& Room::get_projectiles() const {
    return projectiles.get_projectiles();
}

const std::vector<Trap>& Room::get_traps() const { return traps.get_traps(); }
