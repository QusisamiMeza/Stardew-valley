#include "furniture.h"

Furniture::Furniture(TilePos tile, uint16_t zone_id, ItemType type, uint32_t object_id):
        tile(tile), object_id(object_id), zone_id(zone_id), type(type) {}

TilePos Furniture::get_tile() const { return tile; }

uint32_t Furniture::get_object_id() const { return object_id; }

uint16_t Furniture::get_zone_id() const { return zone_id; }

ItemType Furniture::get_type() const { return type; }
