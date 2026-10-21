#include "map.h"

#include <map>

// Propiedad de cada tile, modelada como mapa (y no como switch) para que
// agregar un tile no obligue a tocar logica: solo se suma una entrada.
// Es `const` a scope de archivo: en C++ eso ya le da linkage interno, sin
// necesidad de static ni namespace (ambos prohibidos por la catedra).
const std::map<TileType, bool> SOLID_TILES = {
        {TileType::GRASS, false}, {TileType::DIRT, false},   {TileType::PATH, false},
        {TileType::SAND, false},  {TileType::WATER, true},   {TileType::FLOOR, false},
        {TileType::WALL, true},   {TileType::ROCK, true},    {TileType::TREE, true},
        {TileType::FENCE, true},
};

bool tile_is_solid(TileType tile) {
    auto it = SOLID_TILES.find(tile);
    return it != SOLID_TILES.end() && it->second;
}

Zone::Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height):
        zone_id(id),
        zone_type(type),
        level(dungeon_level),
        zone_width(width),
        zone_height(height),
        tiles(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), TileType::GRASS),
        entity_spawns() {}

uint16_t Zone::id() const { return zone_id; }

ZoneType Zone::type() const { return zone_type; }

uint8_t Zone::dungeon_level() const { return level; }

uint16_t Zone::width() const { return zone_width; }

uint16_t Zone::height() const { return zone_height; }

void Zone::set_tile(uint16_t x, uint16_t y, TileType tile) { tiles[index_at(x, y)] = tile; }

TileType Zone::tile_at(uint16_t x, uint16_t y) const { return tiles[index_at(x, y)]; }

std::size_t Zone::tile_count() const { return tiles.size(); }

bool Zone::is_solid_at(uint16_t x, uint16_t y) const {
    if (!in_bounds(x, y)) {
        return true;
    }
    return tile_is_solid(tile_at(x, y));
}

bool Zone::contains(float x, float y) const {
    return x >= 0.0f && y >= 0.0f && x < static_cast<float>(zone_width) &&
           y < static_cast<float>(zone_height);
}

void Zone::add_entity(const EntitySpawn& entity) { entity_spawns.push_back(entity); }

const std::vector<EntitySpawn>& Zone::entities() const { return entity_spawns; }

const EntitySpawn* Zone::find_entity(EntityKind kind) const {
    for (const EntitySpawn& entity : entity_spawns) {
        if (entity.kind == kind) {
            return &entity;
        }
    }
    return nullptr;
}

bool Zone::in_bounds(uint16_t x, uint16_t y) const {
    return x < zone_width && y < zone_height;
}

std::size_t Zone::index_at(uint16_t x, uint16_t y) const {
    return static_cast<std::size_t>(y) * zone_width + x;
}

Map::Map(std::string name): map_name(std::move(name)), zone_list() {}

const std::string& Map::name() const { return map_name; }

void Map::add_zone(const Zone& zone) { zone_list.push_back(zone); }

std::vector<Zone>& Map::zones() { return zone_list; }

const std::vector<Zone>& Map::zones() const { return zone_list; }

Zone* Map::find_zone(uint16_t zone_id) {
    for (Zone& zone : zone_list) {
        if (zone.id() == zone_id) {
            return &zone;
        }
    }
    return nullptr;
}

const Zone* Map::find_zone(uint16_t zone_id) const {
    for (const Zone& zone : zone_list) {
        if (zone.id() == zone_id) {
            return &zone;
        }
    }
    return nullptr;
}

const Zone* Map::farm_zone() const {
    for (const Zone& zone : zone_list) {
        if (zone.type() == ZoneType::FARM) {
            return &zone;
        }
    }
    return nullptr;
}
