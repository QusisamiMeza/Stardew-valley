#include "zone.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>

// Tablas de conversión a scope de archivo (sin `static`, sin `inline`).
const std::map<ZoneType, const char*> ZONE_TYPE_NAMES = {
        {ZoneType::FARM, "farm"},
        {ZoneType::TOWN, "town"},
        {ZoneType::DUNGEON, "dungeon"},
};

const std::map<std::string, ZoneType> ZONE_TYPE_BY_NAME = {
        {"farm", ZoneType::FARM},
        {"town", ZoneType::TOWN},
        {"dungeon", ZoneType::DUNGEON},
};

// Definición de celda por defecto para índices fuera de la paleta.
const Tile FALLBACK_TILE = default_tile_def();

Zone::Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height):
        zone_id(id),
        zone_type(type),
        level(dungeon_level),
        zone_width(width),
        zone_height(height),
        tile_palette_ref(),
        tile_palette_fallback(1, default_tile_def()),
        tiles(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0),
        entity_spawns() {}

Zone::Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height,
           std::shared_ptr<const std::vector<Tile>> palette_ref):
        zone_id(id),
        zone_type(type),
        level(dungeon_level),
        zone_width(width),
        zone_height(height),
        tile_palette_ref(std::move(palette_ref)),
        tile_palette_fallback(),
        tiles(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), 0),
        entity_spawns() {}

uint16_t Zone::id() const { return zone_id; }

ZoneType Zone::type() const { return zone_type; }

uint8_t Zone::dungeon_level() const { return level; }

uint16_t Zone::width() const { return zone_width; }

uint16_t Zone::height() const { return zone_height; }

const std::vector<Tile>& Zone::palette() const { return palette_storage(); }

void Zone::set_palette(const std::vector<Tile>& new_palette) {
    tile_palette_fallback = new_palette;
    tile_palette_ref.reset();
}

void Zone::set_palette_ref(std::shared_ptr<const std::vector<Tile>> palette_ref) {
    tile_palette_ref = std::move(palette_ref);
    tile_palette_fallback.clear();
}

int Zone::tile_index_of(const std::string& tile_id) const {
    const std::vector<Tile>& tile_defs = palette_storage();
    auto it = std::find_if(tile_defs.begin(), tile_defs.end(),
                           [&tile_id](const Tile& tile) { return tile.id == tile_id; });
    return it != tile_defs.end() ? static_cast<int>(std::distance(tile_defs.begin(), it)) : -1;
}

void Zone::set_tile(uint16_t x, uint16_t y, uint16_t tile_index) {
    tiles[index_at(x, y)] = tile_index;
}

uint16_t Zone::tile_index_at(uint16_t x, uint16_t y) const { return tiles[index_at(x, y)]; }

const Tile& Zone::tile_at(uint16_t x, uint16_t y) const { return tile_def_at(tile_index_at(x, y)); }

std::size_t Zone::tile_count() const { return tiles.size(); }

bool Zone::is_solid_at(uint16_t x, uint16_t y) const {
    if (!in_bounds(x, y)) {
        return true;
    }
    return tile_def_at(tile_index_at(x, y)).is_solid;
}

bool Zone::contains(float x, float y) const {
    return x >= 0.0f && y >= 0.0f && x < static_cast<float>(zone_width) &&
           y < static_cast<float>(zone_height);
}

void Zone::add_entity(const EntitySpawn& entity) { entity_spawns.push_back(entity); }

const std::vector<EntitySpawn>& Zone::entities() const { return entity_spawns; }

const EntitySpawn* Zone::find_entity(EntityKind kind) const {
    auto it = std::find_if(entity_spawns.begin(), entity_spawns.end(),
                           [kind](const EntitySpawn& entity) { return entity.kind == kind; });
    return it != entity_spawns.end() ? &*it : nullptr;
}

bool Zone::in_bounds(uint16_t x, uint16_t y) const { return x < zone_width && y < zone_height; }

std::size_t Zone::index_at(uint16_t x, uint16_t y) const {
    return static_cast<std::size_t>(y) * zone_width + x;
}

const Tile& Zone::tile_def_at(uint16_t tile_index) const {
    const std::vector<Tile>& tile_defs = palette_storage();
    if (tile_defs.empty() || tile_index >= tile_defs.size()) {
        return FALLBACK_TILE;
    }
    return tile_defs[tile_index];
}

const std::vector<Tile>& Zone::palette_storage() const {
    if (tile_palette_ref && !tile_palette_ref->empty()) {
        return *tile_palette_ref;
    }
    return tile_palette_fallback;
}

// Conversiones enum <-> string para tipos de zona.
const char* zone_type_name(ZoneType type) {
    auto it = ZONE_TYPE_NAMES.find(type);
    if (it != ZONE_TYPE_NAMES.end()) {
        return it->second;
    }
    throw std::invalid_argument("zone_type_name: ZoneType desconocido");
}

bool zone_type_from_name(const std::string& name, ZoneType& type) {
    auto it = ZONE_TYPE_BY_NAME.find(name);
    if (it != ZONE_TYPE_BY_NAME.end()) {
        type = it->second;
        return true;
    }
    return false;
}
