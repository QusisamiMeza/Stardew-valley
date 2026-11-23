#ifndef TRAP_MANAGER_H
#define TRAP_MANAGER_H

#include <cstdint>
#include <random>
#include <set>
#include <vector>

#include "../player_registry.h"
#include "../utils/tile_pos.h"
#include "map/map.h"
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

    // Carga las trampas que el editor puso en la zona. El mapa hace falta para conocer las
    // llegadas de portales desde otras zonas (celdas reservadas).
    void load_from_zone(const Map& map, const Zone& zone, uint8_t room_level,
                        const CombatConfig& config, std::mt19937& gen);

    // Vuelve las trampas al estado inicial: inactivas, con demora nueva y sin cooldowns.
    void reset(const CombatConfig& config, std::mt19937& gen);

    void advance(float delta_time, uint16_t zone_id, PlayerRegistry& players,
                 const CombatConfig& config, PlayerDamageManager& damage_manager,
                 EnemyManager& enemies);

    bool has_trap_at(TilePos tile) const;

    const std::vector<Trap>& get_traps() const;

    TrapManager(const TrapManager&) = delete;
    TrapManager& operator=(const TrapManager&) = delete;

private:
    std::vector<Trap> traps;
    uint32_t next_trap_id;

    float generate_initial_delay(std::mt19937& gen, const CombatConfig& config);
};

#endif  // TRAP_MANAGER_H
