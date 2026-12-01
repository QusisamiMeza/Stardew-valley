#ifndef ENEMY_MANAGER_H
#define ENEMY_MANAGER_H

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <unordered_map>
#include <vector>

#include "../../config/combat_config.h"
#include "../movement_system.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/body.h"
#include "../utils/position.h"
#include "../utils/tile_pos.h"
#include "enemy/enemy.h"
#include "map/zone.h"

#include "hit_enemy_result.h"

class PlayerDamageManager;
class ProjectileManager;

using EnemyCreator = std::function<std::unique_ptr<Enemy>(uint32_t, uint32_t, uint16_t, Position,
                                                          const EnemyConfig&)>;
using FreeClusterFinder = std::function<std::vector<TilePos>(TilePos center, std::size_t needed)>;

class EnemyManager {
public:
    EnemyManager();
    ~EnemyManager() = default;

    EnemyManager(EnemyManager&&) noexcept = default;
    EnemyManager& operator=(EnemyManager&&) noexcept = default;

    void spawn_enemies(const Zone& zone, uint8_t room_level,
                       const std::vector<TilePos>& spawn_candidates, const CombatConfig& config,
                       std::mt19937& gen, FreeClusterFinder find_free_cluster);

    void spawn_group(const Zone& zone, EnemyType type, TilePos center, uint32_t group_id,
                     uint8_t room_level, const CombatConfig& config, std::mt19937& gen,
                     FreeClusterFinder find_free_cluster);

    void clear_enemies_and_reset_ids();

    void advance_enemies(float delta_time, const Zone& zone, PlayerRegistry& players,
                         const std::vector<const Body*>& obstacles, const MovementSystem& movement,
                         ProjectileManager& projectiles, PlayerDamageManager& damage_manager,
                         std::mt19937& gen);

    HitEnemyResult hit_enemy(Player& player, TilePos tile, uint16_t energy_cost, std::mt19937& gen);

    Enemy* place_enemy(const Zone& zone, EnemyType type, TilePos tile, uint8_t room_level,
                       const CombatConfig& config);

    void add_enemy(const Zone& zone, std::unique_ptr<Enemy> enemy);

    void collect_enemy_bodies(std::vector<const Body*>& out) const;

    bool contains_skull_enemy() const;

    Enemy* find_alive_enemy_at(TilePos tile);
    bool has_enemy_at(TilePos tile) const;

    uint32_t allocate_enemy_id();
    uint32_t allocate_group_id();

    Player* find_closest_prey(Position from, uint16_t zone_id, PlayerRegistry& players) const;

    const std::vector<std::unique_ptr<Enemy>>& get_enemies() const;

    EnemyManager(const EnemyManager&) = delete;
    EnemyManager& operator=(const EnemyManager&) = delete;

private:
    std::vector<std::unique_ptr<Enemy>> enemies;
    uint32_t next_enemy_id;
    uint32_t next_group_id;
    std::unordered_map<EnemyType, EnemyCreator> enemy_creators;

    std::unique_ptr<Enemy> create_enemy(EnemyType type, uint32_t enemy_id, uint32_t group_id,
                                        uint16_t rl, Position start, const EnemyConfig& stats);

    bool is_vampire_type(EnemyType type) const;

    Position tile_center(TilePos tile) const;

    TilePos tile_position_of(const Enemy& enemy) const;

    void spawn_vampire_pair(const Zone& zone, TilePos center, uint32_t group_id, uint8_t room_level,
                            const CombatConfig& config, std::mt19937& gen,
                            FreeClusterFinder find_free_cluster);
};

#endif  // ENEMY_MANAGER_H
