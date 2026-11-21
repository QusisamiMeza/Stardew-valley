#include "enemy_manager.h"

#include <algorithm>
#include <random>
#include <utility>

#include "enemy/orc.h"
#include "enemy/skeleton.h"
#include "enemy/skull.h"
#include "enemy/vampire.h"
#include "player_damage_manager.h"
#include "projectile_manager.h"

EnemyManager::EnemyManager()
    : enemies(), next_enemy_id(1), next_group_id(1) {
    enemy_creators[EnemyType::SKELETON] = [](uint32_t enemy_id, uint32_t group_id,
                                             uint16_t rl, Position start,
                                             const EnemyConfig& stats) {
        return std::make_unique<Skeleton>(enemy_id, group_id, rl, start, stats);
    };
    enemy_creators[EnemyType::ORC] = [](uint32_t enemy_id, uint32_t group_id,
                                        uint16_t rl, Position start,
                                        const EnemyConfig& stats) {
        return std::make_unique<Orc>(enemy_id, group_id, rl, start, stats);
    };
    enemy_creators[EnemyType::SKULL] = [](uint32_t enemy_id, uint32_t group_id,
                                          uint16_t rl, Position start,
                                          const EnemyConfig& stats) {
        return std::make_unique<Skull>(enemy_id, group_id, rl, start, stats);
    };
    enemy_creators[EnemyType::MALE_VAMPIRE] = [](uint32_t enemy_id, uint32_t group_id,
                                                  uint16_t rl, Position start,
                                                  const EnemyConfig& stats) {
        return std::make_unique<Vampire>(enemy_id, group_id, rl, VampireGender::MALE,
                                          start, stats);
    };
    enemy_creators[EnemyType::FEMALE_VAMPIRE] = [](uint32_t enemy_id, uint32_t group_id,
                                                    uint16_t rl, Position start,
                                                    const EnemyConfig& stats) {
        return std::make_unique<Vampire>(enemy_id, group_id, rl, VampireGender::FEMALE,
                                          start, stats);
    };
}

void EnemyManager::spawn_enemies(const Zone& zone, uint8_t room_level,
                                  const std::vector<TilePos>& spawn_candidates,
                                  const CombatConfig& config, std::mt19937& gen,
                                  FreeClusterFinder find_free_cluster) {
    enemies.clear();
    next_enemy_id = 1;
    next_group_id = 1;

    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    std::vector<EnemyType> available = config.for_level(room_level);
    std::vector<EnemyType> filtered;
    for (const auto& type: available) {
        if (type != EnemyType::FEMALE_VAMPIRE) {
            filtered.push_back(type);
        }
    }

    std::vector<TilePos> candidates = spawn_candidates;
    if (filtered.empty() || candidates.empty()) {
        return;
    }

    std::shuffle(candidates.begin(), candidates.end(), gen);

    const uint8_t min_groups_per_level = 1;
    const uint8_t max_groups_per_level = 2;
    std::uniform_int_distribution<std::size_t> groups_dist(min_groups_per_level,
                                                           max_groups_per_level);
    const std::size_t groups = std::min(groups_dist(gen), candidates.size());

    for (std::size_t i = 0; i < groups && !filtered.empty(); ++i) {
        std::uniform_int_distribution<std::size_t> type_dist(0, filtered.size() - 1);
        const EnemyType chosen_type = filtered[type_dist(gen)];

        spawn_group(zone, chosen_type, candidates[i], allocate_group_id(), room_level, config, gen,
                    find_free_cluster);

        if (chosen_type == EnemyType::SKULL) {
            std::vector<EnemyType> without_skull;
            for (const auto& t: filtered) {
                if (t != EnemyType::SKULL) {
                    without_skull.push_back(t);
                }
            }
            filtered = without_skull;
        }
    }
}

std::unique_ptr<Enemy> EnemyManager::create_enemy(EnemyType type, uint32_t enemy_id,
                                                   uint32_t group_id, uint16_t rl,
                                                   Position start, const EnemyConfig& stats) {
    auto creator = enemy_creators.find(type);
    if (creator == enemy_creators.end()) {
        return nullptr;
    }
    return creator->second(enemy_id, group_id, rl, start, stats);
}

bool EnemyManager::is_vampire_type(EnemyType type) const {
    return type == EnemyType::MALE_VAMPIRE || type == EnemyType::FEMALE_VAMPIRE;
}

Position EnemyManager::tile_center(TilePos tile) const {
    return Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 0.5f);
}

TilePos EnemyManager::tile_position_of(const Enemy& enemy) const {
    const Position pos = enemy.position();
    return TilePos{tile_coord(pos.x), tile_coord(pos.y)};
}

void EnemyManager::spawn_group(const Zone& zone, EnemyType type, TilePos center,
                                uint32_t group_id, uint8_t room_level,
                                const CombatConfig& config, std::mt19937& gen,
                                FreeClusterFinder find_free_cluster) {
    if (is_vampire_type(type)) {
        spawn_vampire_pair(zone, center, group_id, room_level, config, gen, find_free_cluster);
        return;
    }

    const EnemyConfig stats = config.for_type(type);
    std::uniform_int_distribution<std::size_t> size_dist(stats.group_min, stats.group_max);
    const std::size_t wanted = size_dist(gen);

    const std::vector<TilePos> spots = find_free_cluster(center, wanted);
    if (spots.size() < stats.group_min) {
        return;
    }

    for (const TilePos& pos: spots) {
        add_enemy(zone,
                  create_enemy(type, allocate_enemy_id(), group_id, room_level,
                               tile_center(pos), stats));
    }
}

void EnemyManager::spawn_vampire_pair(const Zone& zone, TilePos center, uint32_t group_id,
                                       uint8_t room_level, const CombatConfig& config,
                                       std::mt19937& gen, FreeClusterFinder find_free_cluster) {
    const std::vector<TilePos> spots = find_free_cluster(center, 2);
    if (spots.size() < 2) {
        return;
    }

    auto male = std::make_unique<Vampire>(allocate_enemy_id(), group_id, room_level,
                                           VampireGender::MALE, tile_center(spots[0]),
                                           config.for_type(EnemyType::MALE_VAMPIRE));
    auto female = std::make_unique<Vampire>(allocate_enemy_id(), group_id, room_level,
                                             VampireGender::FEMALE, tile_center(spots[1]),
                                             config.for_type(EnemyType::FEMALE_VAMPIRE));

    male->bind_partner(female.get());
    female->bind_partner(male.get());

    add_enemy(zone, std::move(male));
    add_enemy(zone, std::move(female));
}

void EnemyManager::add_enemy(const Zone& zone, std::unique_ptr<Enemy> enemy) {
    if (enemy == nullptr) {
        return;
    }

    enemy->set_zone_id(zone.id());
    enemies.push_back(std::move(enemy));
}

void EnemyManager::collect_enemy_bodies(std::vector<const Body*>& out) const {
    for (const auto& enemy: enemies) {
        if (enemy != nullptr) {
            out.push_back(&enemy->get_body());
        }
    }
}

bool EnemyManager::contains_skull_enemy() const {
    for (const auto& enemy: enemies) {
        if (enemy != nullptr && enemy->get_type() == EnemyType::SKULL) {
            return true;
        }
    }
    return false;
}

Enemy* EnemyManager::find_alive_enemy_at(TilePos tile) {
    for (auto& enemy: enemies) {
        if (enemy != nullptr && enemy->is_alive() && tile_position_of(*enemy) == tile) {
            return enemy.get();
        }
    }
    return nullptr;
}

bool EnemyManager::has_enemy_at(TilePos tile) const {
    for (const auto& enemy: enemies) {
        if (enemy != nullptr && tile_position_of(*enemy) == tile) {
            return true;
        }
    }
    return false;
}

uint32_t EnemyManager::allocate_enemy_id() { return next_enemy_id++; }

uint32_t EnemyManager::allocate_group_id() { return next_group_id++; }

Player* EnemyManager::find_closest_prey(Position from, uint16_t target_zone_id,
                                       PlayerRegistry& players) const {
    Player* closest = nullptr;
    float best_dist_sq = 0.0f;

    for (auto& [id, player]: players.all()) {
        (void)id;
        if (player.get_body().player_zone_id != target_zone_id || player.is_unconscious()) {
            continue;
        }

        const Position p = player.position();
        const float dist_sq = distance_sq(from, p);

        if (closest == nullptr || dist_sq < best_dist_sq) {
            closest = &player;
            best_dist_sq = dist_sq;
        }
    }

    return closest;
}

const std::vector<std::unique_ptr<Enemy>>& EnemyManager::get_enemies() const {
    return enemies;
}

HitEnemyResult EnemyManager::hit_enemy(Player& player, TilePos tile, uint16_t energy_cost,
                                        std::mt19937& gen) {
    Enemy* hit_target = find_alive_enemy_at(tile);

    if (hit_target == nullptr) {
        return HitEnemyResult{false, std::nullopt};
    }

    uint16_t damage = player.get_damage();
    hit_target->take_damage(damage, player.get_id(), gen);
    player.spend_energy(energy_cost);

    std::optional<DeathEvent> death_event = hit_target->pop_death_event();
    if (death_event.has_value()) {
        for (std::size_t index = 0; index < death_event->drops.size(); ++index) {
            const ItemDropped& drop = death_event->drops[index];
            if (drop.item == ItemType::GOLD) {
                player.add_gold(drop.quantity);
            } else if (drop.item != ItemType::NONE && drop.quantity > 0) {
                player.add_item(drop.item, drop.quantity);
            }
        }
    }

    return HitEnemyResult{true, death_event};
}

Enemy* EnemyManager::place_enemy(const Zone& zone, EnemyType type, TilePos tile,
                                  uint8_t room_level, const CombatConfig& config) {
    auto enemy = create_enemy(type, allocate_enemy_id(), allocate_group_id(),
                              room_level, tile_center(tile), config.for_type(type));
    Enemy* placed = enemy.get();
    add_enemy(zone, std::move(enemy));
    return placed;
}

void EnemyManager::clear_enemies_and_reset_ids() {
    enemies.clear();
    next_enemy_id = 1;
    next_group_id = 1;
}

void EnemyManager::advance_enemies(float delta_time, const Zone& zone, PlayerRegistry& players,
                                    const std::vector<const Body*>& obstacles,
                                    const MovementSystem& movement,
                                    ProjectileManager& projectiles,
                                    PlayerDamageManager& damage_manager, std::mt19937& gen) {
    for (auto& enemy: enemies) {
        if (enemy == nullptr) {
            continue;
        }

        Player* prey = enemy->is_alive()
                               ? find_closest_prey(enemy->position(), zone.id(), players)
                               : nullptr;

        if (prey != nullptr) {
            enemy->chase(prey->get_body());
        } else {
            enemy->forget_prey();
        }

        enemy->update(delta_time, gen);

        if (enemy->is_alive() && enemy->is_moving()) {
            movement.move(zone, enemy->get_body(), enemy->next_position(delta_time), obstacles);
        }

        if (auto proj = enemy->pop_projectile(); proj.has_value()) {
            projectiles.add_projectile(*proj);
        }

        const auto dmg = enemy->pop_melee_hit();
        if (dmg.has_value() && prey != nullptr) {
            damage_manager.damage_player(*prey, *dmg, *this);
        }
    }
}
