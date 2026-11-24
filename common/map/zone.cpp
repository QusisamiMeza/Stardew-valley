#include "zone.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

#include "map/entity_spawn.h"

// Tablas de conversión a scope de archivo (sin `static`, sin `inline`).
const std::map<ZoneType, const char*> ZONE_TYPE_NAMES = {
        {ZoneType::FARM, "farm"},       {ZoneType::TOWN, "town"},
        {ZoneType::DUNGEON, "dungeon"}, {ZoneType::BARN, "barn"},
        {ZoneType::HOUSE, "house"},     {ZoneType::COMMUNITY_CENTER, "community_center"},
};

const std::map<std::string, ZoneType> ZONE_TYPE_BY_NAME = {
        {"farm", ZoneType::FARM},       {"town", ZoneType::TOWN},
        {"dungeon", ZoneType::DUNGEON}, {"barn", ZoneType::BARN},
        {"house", ZoneType::HOUSE},     {"community_center", ZoneType::COMMUNITY_CENTER},
};

// Tipos de zona a los que puede llevar un portal desde cada tipo de zona.
const std::map<ZoneType, std::set<ZoneType>> CONNECTABLE_ZONES = {
        {ZoneType::FARM, {ZoneType::FARM, ZoneType::TOWN, ZoneType::BARN, ZoneType::HOUSE}},
        {ZoneType::TOWN,
         {ZoneType::FARM, ZoneType::TOWN, ZoneType::DUNGEON, ZoneType::COMMUNITY_CENTER}},
        {ZoneType::DUNGEON, {ZoneType::TOWN, ZoneType::DUNGEON}},
        {ZoneType::BARN, {ZoneType::FARM}},
        {ZoneType::HOUSE, {ZoneType::FARM}},
        {ZoneType::COMMUNITY_CENTER, {ZoneType::TOWN}},
};

// Definición de celda por defecto para índices fuera de la paleta.
const Tile FALLBACK_TILE = default_tile_def();

// Desplazamiento reservado para una celda que ningún objeto cubre.
constexpr uint8_t NO_ANCHOR = 0xFF;

Zone::Zone(uint16_t id, ZoneType type, uint8_t dungeon_level, uint16_t width, uint16_t height):
        zone_id(id),
        zone_type(type),
        level(dungeon_level),
        zone_width(width),
        zone_height(height),
        tile_palette_ref(),
        tile_palette_fallback(1, default_tile_def()),
        layers_tiles{{std::vector<uint16_t>(static_cast<std::size_t>(width) * height, 0),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE)}},
        layers_anchors{{TileLayer::DECORATION,
                        std::vector<AnchorOffset>(static_cast<std::size_t>(width) * height,
                                                  AnchorOffset{NO_ANCHOR, NO_ANCHOR})},
                       {TileLayer::FOREGROUND,
                        std::vector<AnchorOffset>(static_cast<std::size_t>(width) * height,
                                                  AnchorOffset{NO_ANCHOR, NO_ANCHOR})}},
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
        layers_tiles{{std::vector<uint16_t>(static_cast<std::size_t>(width) * height, 0),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE),
                      std::vector<uint16_t>(static_cast<std::size_t>(width) * height, NO_TILE)}},
        layers_anchors{{TileLayer::DECORATION,
                        std::vector<AnchorOffset>(static_cast<std::size_t>(width) * height,
                                                  AnchorOffset{NO_ANCHOR, NO_ANCHOR})},
                       {TileLayer::FOREGROUND,
                        std::vector<AnchorOffset>(static_cast<std::size_t>(width) * height,
                                                  AnchorOffset{NO_ANCHOR, NO_ANCHOR})}},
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

int Zone::tile_index_of_asset_path(const std::string& asset_path) const {
    const std::vector<Tile>& tile_defs = palette_storage();
    for (std::size_t index = 0; index < tile_defs.size(); ++index) {
        if (tile_defs[index].asset_path == asset_path) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void Zone::set_tile(uint16_t x, uint16_t y, TileLayer layer, uint16_t tile_index) {
    if (!has_footprint(layer)) {
        layers_tiles[static_cast<std::size_t>(layer)][index_at(x, y)] = tile_index;
        return;
    }

    if (tile_index == NO_TILE) {
        clear_tile(x, y, layer);
        return;
    }

    const Tile& object = tile_def_at(tile_index);
    if (!footprint_in_bounds(x, y, object)) {
        throw std::invalid_argument("Zone::set_tile: el objeto '" + object.id + "' en (" +
                                    std::to_string(x) + ", " + std::to_string(y) +
                                    ") sale de la zona");
    }

    put_object(layer, x, y, tile_index);
}

void Zone::clear_tile(uint16_t x, uint16_t y, TileLayer layer) {
    if (!has_footprint(layer)) {
        layers_tiles[static_cast<std::size_t>(layer)][index_at(x, y)] = NO_TILE;
        return;
    }

    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (object_covers(x, y, anchor_x, anchor_y, layer)) {
        remove_object(layer, anchor_x, anchor_y);
    }
}

uint16_t Zone::tile_index_at(uint16_t x, uint16_t y, TileLayer layer) const {
    return layers_tiles[static_cast<std::size_t>(layer)][index_at(x, y)];
}

bool Zone::has_tile_at(uint16_t x, uint16_t y, TileLayer layer) const {
    return tile_index_at(x, y, layer) != NO_TILE;
}

const Tile& Zone::tile_at(uint16_t x, uint16_t y, TileLayer layer) const {
    return tile_def_at(tile_index_at(x, y, layer));
}

std::size_t Zone::tile_count() const {
    return layers_tiles[static_cast<std::size_t>(TileLayer::BACKGROUND)].size();
}

bool Zone::object_covers(uint16_t x, uint16_t y, uint16_t& anchor_x, uint16_t& anchor_y,
                         TileLayer layer) const {
    if (!in_bounds(x, y) || !has_footprint(layer)) {
        return false;
    }

    const AnchorOffset offset = layers_anchors.at(layer)[index_at(x, y)];
    if (offset.dx == NO_ANCHOR) {
        return false;
    }

    anchor_x = x - offset.dx;
    anchor_y = y - offset.dy;
    return true;
}

bool Zone::is_occupied_at(uint16_t x, uint16_t y) const {
    return std::any_of(entity_spawns.begin(), entity_spawns.end(),
                       [this, x, y](const EntitySpawn& entity) {
                           return is_solid_entity(entity.kind) && is_entity_in_cell(entity, x, y);
                       });
}

bool Zone::is_solid_at(uint16_t x, uint16_t y) const {
    if (!in_bounds(x, y)) {
        return true;
    }

    if (find_entity_at(EntityKind::PORTAL, x, y) != nullptr) {
        return false;
    }

    if (tile_at(x, y, TileLayer::BACKGROUND).is_solid) {
        return true;
    }

    if (has_tile_at(x, y, TileLayer::WALL) && tile_at(x, y, TileLayer::WALL).is_solid) {
        return true;
    }

    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    return object_covers(x, y, anchor_x, anchor_y) &&
           tile_at(anchor_x, anchor_y, TileLayer::FOREGROUND).is_solid;
}

bool Zone::contains(float x, float y) const {
    return x >= 0.0f && y >= 0.0f && x < static_cast<float>(zone_width) &&
           y < static_cast<float>(zone_height);
}

bool Zone::can_connect_to(const Zone& target) const {
    const auto it = CONNECTABLE_ZONES.find(zone_type);
    if (it == CONNECTABLE_ZONES.end() || it->second.count(target.type()) == 0) {
        return false;
    }

    if (zone_type == ZoneType::TOWN && target.type() == ZoneType::DUNGEON) {
        return target.dungeon_level() == DUNGEON_ENTRANCE_LEVEL;
    }

    if (zone_type == ZoneType::DUNGEON) {
        return can_connect_inside_dungeon(target);
    }

    return true;
}

bool Zone::can_connect_inside_dungeon(const Zone& target) const {
    if (level == DUNGEON_ENTRANCE_LEVEL) {
        return target.type() == ZoneType::TOWN || target.dungeon_level() == level + 1;
    }

    return target.type() == ZoneType::DUNGEON &&
           (target.dungeon_level() == DUNGEON_ENTRANCE_LEVEL ||
            target.dungeon_level() == level + 1);
}

void Zone::add_entity(const EntitySpawn& entity) {
    if (entity.kind == EntityKind::BED && count_beds() >= MAX_BEDS_PER_MAP) {
        throw EntityLimitError("ya hay " + std::to_string(MAX_BEDS_PER_MAP) +
                               " camas, que es el maximo");
    }
    entity_spawns.push_back(entity);
}

std::size_t Zone::count_beds() const {
    return std::size_t(std::count_if(
            entity_spawns.begin(), entity_spawns.end(),
            [](const EntitySpawn& entity) { return entity.kind == EntityKind::BED; }));
}

const std::vector<EntitySpawn>& Zone::entities() const { return entity_spawns; }

const EntitySpawn* Zone::find_entity(EntityKind kind) const {
    for (const EntitySpawn& entity: entity_spawns) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == kind) {
            return &entity;
        }
    }

    return nullptr;
}

const EntitySpawn* Zone::find_entity_at(EntityKind kind, uint16_t x, uint16_t y) const {
    for (const EntitySpawn& entity: entity_spawns) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == kind && is_entity_in_cell(entity, x, y)) {
            return &entity;
        }
    }

    return nullptr;
}

const EntitySpawn* Zone::find_entity_by_label(EntityKind kind, const std::string& label) const {
    for (const EntitySpawn& entity: entity_spawns) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == kind && entity.label == label) {
            return &entity;
        }
    }
    return nullptr;
}

bool Zone::remove_entity_at(EntityKind kind, uint16_t x, uint16_t y) {
    auto it = std::find_if(entity_spawns.begin(), entity_spawns.end(),
                           [this, kind, x, y](const EntitySpawn& entity) {
                               return entity.kind == kind && is_entity_in_cell(entity, x, y);
                           });
    if (it == entity_spawns.end()) {
        return false;
    }

    entity_spawns.erase(it);
    return true;
}

bool Zone::is_entity_in_cell(const EntitySpawn& entity, uint16_t x, uint16_t y) const {
    return std::floor(entity.x) == static_cast<float>(x) &&
           std::floor(entity.y) == static_cast<float>(y);
}

bool Zone::in_bounds(uint16_t x, uint16_t y) const { return x < zone_width && y < zone_height; }

std::size_t Zone::index_at(uint16_t x, uint16_t y) const {
    return static_cast<std::size_t>(y) * zone_width + x;
}

bool Zone::footprint_in_bounds(uint16_t x, uint16_t y, const Tile& object) const {
    return x + object.footprint_w <= zone_width && y + object.footprint_h <= zone_height;
}

void Zone::put_object(TileLayer layer, uint16_t x, uint16_t y, uint16_t tile_index) {
    const Tile& object = tile_def_at(tile_index);
    const uint16_t width = object.footprint_w;
    const uint16_t height = object.footprint_h;

    // Primero se borran los objetos que la huella pisa, incluido uno anclado en (x, y).
    for (uint16_t cell_y = y; cell_y < y + height; ++cell_y) {
        for (uint16_t cell_x = x; cell_x < x + width; ++cell_x) {
            clear_tile(cell_x, cell_y, layer);
        }
    }

    layers_tiles[static_cast<std::size_t>(layer)][index_at(x, y)] = tile_index;
    std::vector<AnchorOffset>& anchors = layers_anchors.at(layer);
    for (uint16_t cell_y = y; cell_y < y + height; ++cell_y) {
        for (uint16_t cell_x = x; cell_x < x + width; ++cell_x) {
            anchors[index_at(cell_x, cell_y)] = AnchorOffset{static_cast<uint8_t>(cell_x - x),
                                                             static_cast<uint8_t>(cell_y - y)};
        }
    }
}

void Zone::remove_object(TileLayer layer, uint16_t x, uint16_t y) {
    std::vector<uint16_t>& objects = layers_tiles[static_cast<std::size_t>(layer)];
    const uint16_t tile_index = objects[index_at(x, y)];
    if (tile_index == NO_TILE) {
        return;
    }

    const Tile& object = tile_def_at(tile_index);
    const uint16_t last_x = std::min<uint16_t>(x + object.footprint_w, zone_width);
    const uint16_t last_y = std::min<uint16_t>(y + object.footprint_h, zone_height);

    // Solo se desmarcan las celdas que apuntan a este ancla.
    std::vector<AnchorOffset>& anchors = layers_anchors.at(layer);
    for (uint16_t cell_y = y; cell_y < last_y; ++cell_y) {
        for (uint16_t cell_x = x; cell_x < last_x; ++cell_x) {
            AnchorOffset& offset = anchors[index_at(cell_x, cell_y)];
            if (offset.dx == cell_x - x && offset.dy == cell_y - y) {
                offset = AnchorOffset{NO_ANCHOR, NO_ANCHOR};
            }
        }
    }
    objects[index_at(x, y)] = NO_TILE;
}

bool Zone::has_footprint(TileLayer layer) {
    return layer == TileLayer::DECORATION || layer == TileLayer::FOREGROUND;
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
