#ifndef ROOM_H
#define ROOM_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <set>
#include <unordered_set>
#include <vector>

#include "../../config/combat_config.h"
#include "../game_event_log.h"
#include "../movement_system.h"
#include "../player.h"
#include "../player_registry.h"
#include "../utils/interaction.h"
#include "../utils/tile_pos.h"
#include "enemy/enemy.h"
#include "map/zone.h"

#include "mineral_catalog.h"
#include "mineral_rock.h"
#include "trap.h"

struct DungeonChest {
    TilePos position;
    uint16_t gold_reward = 100;
    bool opened = false;
};

struct HitEnemyResult {
    bool hit_occurred = false;
    std::optional<DeathEvent> death_event = std::nullopt;

    operator bool() const { return hit_occurred; }
};

// Administra un piso o nivel específico de la mazmorra.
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
    // Si la roca es destruida, libera el tile en la zona para que vuelva a ser transitable.
    bool hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                  GameEventLog& events, uint16_t energy_cost = 2);

    HitEnemyResult hit_enemy(Player& player, TilePos tile, uint16_t energy_cost = 2);
    // Abre un cofre abandonado en la posición tile y otorga su recompensa de oro al jugador.
    bool open_chest(Player& player, TilePos tile);

    bool has_skull() const;
    bool player_took_damage(uint32_t player_id) const;
    void clear_player_damage_status(uint32_t player_id);

    // Spawnea enemigos alrededor de los hints del editor.
    // Si ya habia enemigos, los limpia y spawnea//
    // Si no hay hints del editor, usa todas las celdas
    void spawn_enemies(const Zone& zone);

    // Pone pinches y lanzallamas al azar, sin tocar las celdas reservadas.
    void spawn_traps(const Zone& zone, const std::set<TilePos>& reserved);

    // Pone un enemigo del tipo dado en el centro de la celda, sin validarla.
    // Un vampiro queda sin pareja. Devuelve el enemigo creado.
    // Pensado para los tests: evita el azar del spawn.
    Enemy* place_enemy(const Zone& zone, EnemyType type, TilePos tile);

    // Limpia las rocas existentes de la sala
    void clear_minerals(Zone& zone);

    void collect_bodies(std::vector<const Body*>& out) const;

    void update(float delta_time, const Zone& zone, PlayerRegistry& players,
                const std::vector<const Body*>& obstacles, const MovementSystem& movement);

    void reset(Zone& zone, const MineralCatalog& catalog, uint8_t mineral_count,
               const std::set<TilePos>& reserved = {});
    void fill_snapshot(WorldSnapshot& out) const;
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
    // Grupos por sala
    uint8_t min_groups_per_level = 1;
    uint8_t max_groups_per_level = 2;
    uint32_t next_enemy_id = 1;
    uint32_t next_spawn_group_id = 1;
    uint32_t next_projectile_id = 1;
    uint32_t next_trap_id = 1;
    uint32_t next_rock_id;
    std::vector<MineralRock> rocks;
    std::vector<TilePos> enemy_spawn_hints;
    std::vector<DungeonChest> chests;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<Projectile> projectiles;
    std::vector<Trap> traps;
    MineralRock* find_rock_at(TilePos tile);
    DungeonChest* find_chest_at(TilePos tile);
    std::vector<FlameSetup> collect_flamethrower_walls(const Zone& zone,
                                                       const std::set<TilePos>& reserved) const;
    std::unordered_set<uint32_t> damaged_players;
    bool is_tile_occupied(const Zone& zone, TilePos tile) const;
    std::vector<TilePos> collect_walkable_tiles(const Zone& zone,
                                                const std::set<TilePos>& reserved) const;

    // Celdas donde puede pararse un enemigo: las transitables sin roca ni
    // ninguna entidad (portal, cofre) encima.
    std::vector<TilePos> collect_spawnable_tiles(const Zone& zone) const;

    void damage_player(Player& victim, uint16_t damage);

    void update_projectiles(float delta_time, const Zone& zone, PlayerRegistry& players,
                            const MovementSystem& movement);

    void update_traps(float delta_time, PlayerRegistry& players);

    void spawn_spikes(const Zone& zone, const std::set<TilePos>& reserved);

    void spawn_flamethrowers(const Zone& zone, const std::set<TilePos>& reserved);

    void spawn_group(const Zone& zone, EnemyType type, TilePos center, uint32_t group_id);

    // La pareja de vampiros: uno de cada sexo, enlazados entre si.
    void spawn_vampire_pair(const Zone& zone, const TilePos center, uint32_t group_id);

    void add_enemy(const Zone& zone, std::unique_ptr<Enemy> enemy);

    void check_blood_spilled(const Player& player);

    float random_initial_delay();

    bool is_near_portal(const Zone& zone, TilePos tile) const;

    bool has_trap_at(TilePos tile) const;

    std::vector<TilePos> find_free_cluster(const Zone& zone, TilePos center,
                                           std::size_t needed) const;

    Player* find_closest_prey(Position from, PlayerRegistry& players) const;

    Enemy* find_alive_enemy_at(TilePos tile);
    bool has_enemy_at(TilePos tile) const;

    uint32_t take_enemy_id();
    uint32_t take_group_id();


    CombatConfig config;
};

#endif  // ROOM_H
