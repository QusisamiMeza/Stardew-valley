#ifndef DUNGEON_H
#define DUNGEON_H

#include <cstdint>
#include <vector>

#include "map/map.h"
#include "map/zone.h"
#include "../player.h"
#include "../utils/tile_pos.h"
#include "mineral_catalog.h"
#include "room.h"

// Administra el conjunto de niveles de la mazmorra.
class Dungeon {
public:
    Dungeon();

    ~Dungeon() = default;

    // Inicializa las salas correspondientes a cada zona de tipo DUNGEON del mapa
    void initialize(Map& world_map);

    // Retorna la sala correspondiente a un zone_id o nullptr si no pertenece a la mazmorra
    Room* find_room(uint16_t zone_id);
    const Room* find_room(uint16_t zone_id) const;

    // Procesa el picado de una roca en la zona dada
    bool handle_pickaxe(Player& player, Zone& zone, TilePos tile);

    // Procesa la interacción con objetos (cofres) en la zona dada
    bool handle_interaction(Player& player, Zone& zone, TilePos tile);

    // Regeneración diaria de minerales y respawn de enemigos
    void advance_day(Map& world_map);

    const std::vector<Room>& get_rooms() const;
    const MineralCatalog& get_catalog() const;

    Dungeon(const Dungeon&) = delete;
    Dungeon& operator=(const Dungeon&) = delete;

    Dungeon(Dungeon&&) noexcept = default;
    Dungeon& operator=(Dungeon&&) noexcept = default;

private:
    MineralCatalog mineral_catalog;
    std::vector<Room> rooms;

    const uint8_t DEFAULT_MINERALS_PER_ROOM = 5;
};

#endif  // DUNGEON_H

