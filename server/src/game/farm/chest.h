#ifndef CHEST_H
#define CHEST_H

#include <cstddef>
#include <cstdint>

#include "../utils/body.h"
#include "../utils/item_container.h"
#include "../utils/tile_pos.h"
#include "map/zone.h"

const std::size_t CHEST_CAPACITY = 30;

inline bool can_hold_chest(const Zone& zone, TilePos tile) {
    if (zone.is_solid_at(tile.x, tile.y) || zone.is_occupied_at(tile.x, tile.y)) {
        return false;
    }
    return zone.find_entity_at(EntityKind::PORTAL, tile.x, tile.y) == nullptr &&
           zone.find_entity_at(EntityKind::BED, tile.x, tile.y) == nullptr;
}

// Un cofre colocado por un jugador en la casa, con su propio inventario.
// Concecptualmente distinto a los cofres de las cavernas.
//
// Choca como un cuerpo que ocupa su celda entera, igual que los animales: no
// se agrega al mapa, asi la Zone sigue siendo el .toml tal cual.
class Chest {
public:
    Chest(TilePos tile, uint16_t zone_id, uint32_t id = 0):
            id(id), tile(tile), body(tile_body(tile, zone_id)) {}

    uint32_t get_id() const { return id; }
    TilePos get_tile() const { return tile; }
    uint16_t get_zone_id() const { return body.player_zone_id; }

    ItemContainer& get_items() { return items; }
    const ItemContainer& get_items() const { return items; }

    const Body& get_body() const { return body; }

private:
    uint32_t id = 0;
    TilePos tile;
    ItemContainer items = ItemContainer(CHEST_CAPACITY);
    Body body;
};

#endif  // CHEST_H
