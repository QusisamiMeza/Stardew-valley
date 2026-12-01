#ifndef DUNGEON_H
#define DUNGEON_H

#include <cstdint>
#include <set>
#include <vector>

#include "../game_event_log.h"
#include "../player.h"
#include "../utils/tile_pos.h"
#include "map/map.h"
#include "map/zone.h"

#include "mineral_catalog.h"
#include "room.h"

// Administra el conjunto de niveles de la mazmorra.
class Dungeon {
public:
    // Los minerales salen de los datos del juego (GameData::minerals).
    explicit Dungeon(const MineralTable& minerals);

    ~Dungeon() = default;

    // Inicializa las salas correspondientes a cada zona de tipo DUNGEON del mapa
    void initialize(Map& world_map, const CombatConfig& combat_config);

    // Retorna la sala correspondiente a un zone_id o nullptr si no pertenece a la mazmorra
    Room* find_room(uint16_t zone_id);

    // Procesa el picado de una roca en la zona dada
    bool handle_pickaxe(Player& player, Zone& zone, TilePos tile, GameEventLog& events,
                        uint16_t energy_cost = 2);

    HitEnemyResult handle_sword(Player& player, const Zone& zone, TilePos tile,
                                uint16_t energy_cost = 2);

    bool is_skull_room(uint16_t zone_id) const;
    bool player_took_damage_in_room(uint16_t zone_id, uint32_t player_id) const;
    void clear_player_damage_in_room(uint16_t zone_id, uint32_t player_id);

    // Procesa la interacción con objetos (cofres) en la zona dada
    bool handle_interaction(Player& player, const Zone& zone, TilePos tile);

    // Regeneración diaria de minerales y respawn de enemigos
    void advance_day(Map& world_map);

    // Cambia de nivel en la mazmorra teletransportando al jugador (cheat).
    bool change_level(Player& player, const Map& world_map, int32_t levels_delta);
    void reset_room(Zone& zone, const Map& world_map);

    const std::vector<Room>& get_rooms() const;
    const MineralCatalog& get_catalog() const;

    void collect_bodies(std::vector<const Body*>& out) const;
    void update(float delta_time, const Map& map, PlayerRegistry& players,
                const std::vector<const Body*>& obstacles, const MovementSystem& movement,
                const std::set<uint16_t>& occupied_zones);
    void fill_snapshot(WorldSnapshot& out, const std::set<uint16_t>& occupied_zones) const;

    Dungeon(const Dungeon&) = delete;
    Dungeon& operator=(const Dungeon&) = delete;

    Dungeon(Dungeon&&) noexcept = default;
    Dungeon& operator=(Dungeon&&) noexcept = default;

private:
    MineralCatalog mineral_catalog;
    std::vector<Room> rooms;

    const uint8_t DEFAULT_MINERALS_PER_ROOM = 5;

    std::set<TilePos> reserved_spawn_tiles(const Zone& zone, const Map& world_map) const;
    void reserve_portal_targets(const Zone& zone, const Map& world_map,
                                std::set<TilePos>& reserved) const;
    void reserve_next_portal_access(const Zone& zone, std::set<TilePos>& reserved) const;
    void reserve_walkable_neighbors(const Zone& zone, TilePos center,
                                    std::set<TilePos>& reserved) const;
};

#endif  // DUNGEON_H
