#include "map.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

constexpr std::string_view GLYPH_POOL =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-~^*!:;+()@%&?";

Map::Map(std::string name):
        map_name(std::move(name)),
        map_palette(1, default_tile_def()),
        palette_ref(std::make_shared<std::vector<Tile>>(map_palette)),
        zone_list() {}

Map::Map(const Map& other):
        map_name(other.map_name),
        map_palette(other.map_palette),
        palette_ref(std::make_shared<std::vector<Tile>>(*other.palette_ref)),
        zone_list(other.zone_list) {
    for (Zone& zone: zone_list) {
        zone.set_palette_ref(palette_ref);
    }
}

Map& Map::operator=(const Map& other) {
    if (this == &other) {
        return *this;
    }

    map_name = other.map_name;
    map_palette = other.map_palette;
    palette_ref = std::make_shared<std::vector<Tile>>(*other.palette_ref);
    zone_list = other.zone_list;

    for (Zone& zone: zone_list) {
        zone.set_palette_ref(palette_ref);
    }

    return *this;
}

const std::string& Map::name() const { return map_name; }

void Map::set_name(const std::string& name) { map_name = name; }

const std::vector<Tile>& Map::palette() const { return *palette_ref; }

void Map::set_palette(const std::vector<Tile>& new_palette) {
    map_palette = new_palette;
    *palette_ref = map_palette;
    sync_zone_palettes();
}

uint16_t Map::add_tile(const Tile& def) {
    const int existing = tile_index_of(def.id);

    if (existing >= 0) {
        const uint16_t index = static_cast<uint16_t>(existing);
        Tile updated = def;

        if (glyph_taken(updated.glyph, existing)) {
            updated.glyph = (*palette_ref)[index].glyph;
        }

        (*palette_ref)[index] = updated;
        map_palette = *palette_ref;
        sync_zone_palettes();
        return index;
    }

    if (palette_ref->size() >= MAX_PALETTE_SIZE) {
        throw std::invalid_argument("Map::add_tile: la paleta no puede tener mas de " +
                                    std::to_string(MAX_PALETTE_SIZE) + " celdas");
    }

    Tile added = def;
    if (glyph_taken(added.glyph, -1)) {
        added.glyph = free_glyph();
    }
    palette_ref->push_back(added);
    map_palette = *palette_ref;
    sync_zone_palettes();
    return static_cast<uint16_t>(palette_ref->size() - 1);
}

int Map::tile_index_of(const std::string& id) const {
    const std::vector<Tile>& tile_defs = *palette_ref;
    auto it = std::find_if(tile_defs.begin(), tile_defs.end(),
                           [&id](const Tile& tile) { return tile.id == id; });
    return it != tile_defs.end() ? static_cast<int>(std::distance(tile_defs.begin(), it)) : -1;
}

void Map::add_zone(const Zone& zone) {
    Zone copy = zone;
    copy.set_palette_ref(palette_ref);
    zone_list.push_back(copy);
}

std::vector<Zone>& Map::zones() { return zone_list; }

const std::vector<Zone>& Map::zones() const { return zone_list; }

Zone* Map::find_zone(uint16_t zone_id) {
    auto it = std::find_if(zone_list.begin(), zone_list.end(),
                           [zone_id](const Zone& zone) { return zone.id() == zone_id; });
    return it != zone_list.end() ? &*it : nullptr;
}

const Zone* Map::find_zone(uint16_t zone_id) const {
    auto it = std::find_if(zone_list.begin(), zone_list.end(),
                           [zone_id](const Zone& zone) { return zone.id() == zone_id; });
    return it != zone_list.end() ? &*it : nullptr;
}

const Zone* Map::farm_zone() const {
    auto it = std::find_if(zone_list.begin(), zone_list.end(),
                           [](const Zone& zone) { return zone.type() == ZoneType::FARM; });
    return it != zone_list.end() ? &*it : nullptr;
}

std::size_t Map::max_players() const {
    std::size_t beds = 0;
    for (const Zone& zone: zone_list) {
        if (zone.type() != ZoneType::HOUSE) {
            continue;
        }
        const std::vector<EntitySpawn>& entities = zone.entities();
        beds += std::size_t(std::count_if(entities.begin(), entities.end(), [](const auto& entity) {
            return entity.kind == EntityKind::BED;
        }));
    }

    return beds;
}

void Map::sync_zone_palettes() {
    for (Zone& zone: zone_list) {
        zone.set_palette_ref(palette_ref);
    }
}

bool Map::glyph_taken(const std::string& glyph, int ignore_index) const {
    // Un glifo de otro largo o el de celda vacía nunca son válidos: se tratan como ocupados para
    // que add_tile asigne uno libre (o conserve el que la celda ya tenía).
    if (glyph.size() != GLYPH_WIDTH || glyph == EMPTY_GLYPH) {
        return true;
    }

    const std::vector<Tile>& tile_defs = *palette_ref;
    std::size_t index = 0;
    return std::any_of(
            tile_defs.begin(), tile_defs.end(), [&glyph, &index, ignore_index](const Tile& tile) {
                const bool taken = static_cast<int>(index) != ignore_index && tile.glyph == glyph;
                ++index;
                return taken;
            });
}

std::string Map::free_glyph() const {
    for (char first: GLYPH_POOL) {
        for (char second: GLYPH_POOL) {
            const std::string glyph{first, second};
            if (!glyph_taken(glyph, -1)) {
                return glyph;
            }
        }
    }
    throw std::invalid_argument(
            "Map::add_tile: no hay mas glifos libres para asignar a una nueva celda");
}
