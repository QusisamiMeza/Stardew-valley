#ifndef TRAP_MANAGER_H
#define TRAP_MANAGER_H

#include <cstdint>
#include <random>
#include <set>
#include <vector>

#include "../player_registry.h"
#include "../utils/tile_pos.h"
#include "map/zone.h"
#include "trap.h"

class EnemyManager;
class PlayerDamageManager;

struct CombatConfig;

class TrapManager {
public:
    TrapManager();
    ~TrapManager() = default;

    TrapManager(TrapManager&&) noexcept = default;
    TrapManager& operator=(TrapManager&&) noexcept = default;

    void spawn(const Zone& zone, uint8_t room_level, const std::set<TilePos>& reserved,
               const std::vector<TilePos>& walkable_candidates,
               const CombatConfig& config, std::mt19937& gen);

    void advance(float delta_time, uint16_t zone_id, PlayerRegistry& players,
                 const CombatConfig& config, PlayerDamageManager& damage_manager,
                 EnemyManager& enemies);

    bool has_trap_at(TilePos tile) const;

    
    TrapManager(const TrapManager&) = delete;
    TrapManager& operator=(const TrapManager&) = delete;

private:
    std::vector<Trap> traps;
    uint32_t next_trap_id;

    bool is_adjacent_to_portal(const Zone& zone, TilePos tile) const;
    std::vector<FlameSetup> collect_flamethrower_damage_tiles(const Zone& zone,
                                                               const std::set<TilePos>& reserved) const;
    float generate_initial_delay(std::mt19937& gen, const CombatConfig& config);
    void spawn_spikes(const Zone& zone, const std::vector<TilePos>& walkable_candidates,
                      const CombatConfig& config, std::mt19937& gen);
    void spawn_flamethrowers(const Zone& zone, const std::set<TilePos>& reserved,
                             const CombatConfig& config, std::mt19937& gen);
};

#endif  // TRAP_MANAGER_H
