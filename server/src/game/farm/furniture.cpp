#include "furniture.h"

Furniture::Furniture(TilePos tile, uint16_t zone_id, ItemType type):
        tile(tile), zone_id(zone_id), type(type) {}

TilePos Furniture::get_tile() const { return tile; }

uint16_t Furniture::get_zone_id() const { return zone_id; }

ItemType Furniture::get_type() const { return type; }
