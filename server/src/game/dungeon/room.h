#ifndef ROOM_H
#define ROOM_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <set>
#include <vector>

#include "../../config/combat_config.h"
#include "../game_event_log.h"
#include "../movement_system.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/tile_pos.h"
#include "enemy/enemy.h"
#include "map/zone.h"

#include "dungeon_chest.h"
#include "enemy_manager.h"
#include "hit_enemy_result.h"
#include "mineral_catalog.h"
#include "mineral_manager.h"
#include "player_damage_manager.h"
#include "projectile_manager.h"
#include "trap_manager.h"

// Administra un piso o nivel específico de la mazmorra como fachada que
// delega en componentes con una sola responsabilidad.
class Room {
public:
    Room(uint16_t zone_id, uint8_t room_level, const CombatConfig& config = CombatConfig());

    ~Room() = default;

    uint16_t get_zone_id() const;
    uint8_t get_level() const;

    // Carga los hints del editor (cofres y puntos de spawn de enemigos) desde la zona
    void load_editor_hints(const Zone& zone);

    // Spawnea rocas minerales en celdas transitables de la zona
    void spawn_minerals(Zone& zone, const MineralCatalog& catalog, uint8_t count,
                        const std::set<TilePos>& reserved = {});

    // Aplica el golpe del pico a una roca en la posición tile.
    bool hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                  GameEventLog& events, uint16_t energy_cost = 2);

    HitEnemyResult hit_enemy(Player& player, TilePos tile, uint16_t energy_cost = 2);
    // Abre un cofre abandonado en la posición tile y otorga su recompensa de oro al jugador.
    bool open_chest(Player& player, TilePos tile);

    bool contains_skull_enemy() const;
    bool player_received_damage(uint32_t player_id) const;
    void clear_player_damage_record(uint32_t player_id);

    // Spawnea enemigos alrededor de los hints del editor.
    void spawn_enemies(const Zone& zone);

    // Pone pinches y lanzallamas al azar, sin tocar las celdas reservadas.
    void spawn_traps(const Zone& zone, const std::set<TilePos>& reserved);

    // Pone un enemigo del tipo dado en el centro de la celda, sin validarla.
    Enemy* place_enemy(const Zone& zone, EnemyType type, TilePos tile);

    // Limpia las rocas existentes de la sala
    void clear_minerals(Zone& zone);

    void collect_enemy_bodies(std::vector<const Body*>& out) const;

    void advance_simulation(float delta_time, const Zone& zone, PlayerRegistry& players,
                            const std::vector<const Body*>& obstacles,
                            const MovementSystem& movement);

    void reset_room_contents(Zone& zone, const MineralCatalog& catalog, uint8_t mineral_count,
                             const std::set<TilePos>& reserved = {});
    void append_entities_to_snapshot(WorldSnapshot& out) const;
    const std::vector<MineralRock>& get_rocks() const;
    const std::vector<TilePos>& get_enemy_spawn_hints() const;
    const std::vector<DungeonChest>& get_chests() const;
    const std::vector<std::unique_ptr<Enemy>>& get_enemies() const;
    const std::vector<Projectile>& get_projectiles() const;

    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

    Room(Room&&) noexcept = default;
    Room& operator=(Room&&) noexcept = default;

private:
    uint16_t zone_id;
    uint8_t room_level;
    std::mt19937 gen;
    CombatConfig config;

    std::vector<TilePos> enemy_spawn_hints;
    std::vector<DungeonChest> chests;
    MineralManager minerals;
    EnemyManager enemies;
    ProjectileManager projectiles;
    TrapManager traps;
    PlayerDamageManager damage_manager;

    void load_spawn_hints_from_zone(const Zone& zone);
    void load_chests_from_zone(const Zone& zone);
    DungeonChest* find_chest_at(TilePos tile);

    bool is_tile_occupied(const Zone& zone, TilePos tile) const;
    std::vector<TilePos> collect_unoccupied_walkable_tiles(const Zone& zone,
                                                           const std::set<TilePos>& reserved) const;
    std::vector<TilePos> collect_enemy_spawn_tiles(const Zone& zone) const;
    std::vector<TilePos> collect_free_tiles_around(const Zone& zone, TilePos center,
                                                   std::size_t needed) const;
};

#endif  // ROOM_H
