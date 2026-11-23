#ifndef FURNITURE_H
#define FURNITURE_H

#include <cstdint>

#include "../../../../common/map/zone.h"
#include "../../../../common/protocol/protocol_enums.h"
#include "../utils/tile_pos.h"

// Una decoración colocada por un jugador. A diferencia del cofre no tiene
// Body: es decorativa y no bloquea el movimiento.
inline bool can_hold_furniture(const Zone& zone, TilePos tile) {
    if (zone.is_solid_at(tile.x, tile.y) || zone.is_occupied_at(tile.x, tile.y)) {
        return false;
    }
    return zone.find_entity_at(EntityKind::PORTAL, tile.x, tile.y) == nullptr &&
           zone.find_entity_at(EntityKind::BED, tile.x, tile.y) == nullptr &&
           zone.find_entity_at(EntityKind::NPC, tile.x, tile.y) == nullptr;
}

class Furniture {
public:
    Furniture(TilePos tile, uint16_t zone_id, ItemType type, uint32_t object_id);

    TilePos get_tile() const;
    uint32_t get_object_id() const;
    uint16_t get_zone_id() const;
    ItemType get_type() const;

private:
    TilePos tile;
    uint32_t object_id;
    uint16_t zone_id;
    ItemType type;
};

#endif  // FURNITURE_H
