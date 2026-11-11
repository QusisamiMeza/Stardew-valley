#ifndef ROOM_H
#define ROOM_H

#include <cstdint>
#include <vector>

#include "map/zone.h"
#include "../player.h"
#include "../utils/tile_pos.h"
#include "mineral_catalog.h"
#include "mineral_rock.h"

struct DungeonChest {
    TilePos position;
    uint16_t gold_reward = 100;
    bool opened = false;
};

// Administra un piso o nivel específico de la mazmorra.
class Room {
public:
    Room(uint16_t zone_id, uint8_t room_level);

    ~Room() = default;

    uint16_t get_zone_id() const;
    uint8_t get_level() const;

    // Carga los hints del editor (cofres y puntos de spawn de enemigos) desde la zona
    void load_editor_hints(const Zone& zone);

    // Spawnea rocas minerales en celdas transitables de la zona
    void spawn_minerals(Zone& zone, const MineralCatalog& catalog, uint8_t count);

    // Aplica el golpe del pico a una roca en la posición tile.
    // Si la roca es destruida, libera el tile en la zona para que vuelva a ser transitable.
    bool hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                  uint16_t energy_cost = 2);

    // Abre un cofre abandonado en la posición tile y otorga su recompensa de oro al jugador.
    bool open_chest(Player& player, TilePos tile);

    // Spawnea enemigos alrededor de los hints del editor
    void spawn_enemies(Zone& zone);

    // Limpia las rocas existentes de la sala
    void clear_minerals(Zone& zone);

    const std::vector<MineralRock>& get_rocks() const;
    const std::vector<TilePos>& get_enemy_spawn_hints() const;
    const std::vector<DungeonChest>& get_chests() const;

    Room(const Room&) = delete;
    Room& operator=(const Room&) = delete;

    Room(Room&&) noexcept = default;
    Room& operator=(Room&&) noexcept = default;

private:
    uint16_t zone_id;
    uint8_t room_level;
    uint32_t next_rock_id;
    std::vector<MineralRock> rocks;
    std::vector<TilePos> enemy_spawn_hints;
    std::vector<DungeonChest> chests;

    MineralRock* find_rock_at(TilePos tile);
    DungeonChest* find_chest_at(TilePos tile);
    bool is_tile_occupied(TilePos tile) const;
    std::vector<TilePos> collect_walkable_tiles(const Zone& zone) const;
};

#endif  // ROOM_H

