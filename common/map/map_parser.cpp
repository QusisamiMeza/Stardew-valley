#include "map_parser.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

MapParseError::MapParseError(const std::string& message): std::runtime_error(message) {}

MapParser::MapParser() {}

int64_t MapParser::require_int(const toml::table& node, const std::string& key,
                               const std::string& context) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        throw MapParseError(context + ": falta la clave '" + key + "'");
    }

    auto number = value->value<int64_t>();
    if (!number) {
        throw MapParseError(context + ": '" + key + "' debe ser un numero entero");
    }

    return *number;
}

float MapParser::require_float(const toml::table& node, const std::string& key,
                               const std::string& context) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        throw MapParseError(context + ": falta la clave '" + key + "'");
    }

    auto number = value->value<double>();
    if (!number) {
        throw MapParseError(context + ": '" + key + "' debe ser un numero");
    }

    return static_cast<float>(*number);
}

std::string MapParser::require_string(const toml::table& node, const std::string& key,
                                      const std::string& context) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        throw MapParseError(context + ": falta la clave '" + key + "'");
    }

    auto text = value->value<std::string>();
    if (!text) {
        throw MapParseError(context + ": '" + key + "' debe ser un texto");
    }

    return *text;
}

std::string MapParser::optional_string(const toml::table& node, const std::string& key) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        return "";
    }

    auto text = value->value<std::string>();
    return text ? *text : "";
}

bool MapParser::optional_bool(const toml::table& node, const std::string& key,
                              const std::string& context) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        return false;
    }

    auto flag = value->value<bool>();
    if (!flag) {
        throw MapParseError(context + ": '" + key + "' debe ser true o false");
    }

    return *flag;
}

uint8_t MapParser::optional_footprint(const toml::table& node, const std::string& key,
                                      const std::string& context) const {
    const toml::node* value = node.get(key);

    if (value == nullptr) {
        return 1;
    }

    auto size = value->value<int64_t>();
    if (!size || *size < 1 || *size > MAX_FOOTPRINT) {
        throw MapParseError(context + ": '" + key + "' debe ser un entero entre 1 y " +
                            std::to_string(MAX_FOOTPRINT));
    }

    return static_cast<uint8_t>(*size);
}

uint16_t MapParser::checked_dimension(int64_t raw, const std::string& key,
                                      const std::string& context) const {
    if (raw <= 0 || raw > 4096) {
        throw MapParseError(context + ": '" + key + "' debe estar entre 1 y 4096");
    }

    return static_cast<uint16_t>(raw);
}

uint16_t MapParser::checked_id(int64_t raw, const std::string& key,
                               const std::string& context) const {
    if (raw < 0 || raw > 65535) {
        throw MapParseError(context + ": '" + key + "' debe estar entre 0 y 65535");
    }

    return static_cast<uint16_t>(raw);
}

ZoneType MapParser::parse_zone_type(const std::string& name, const std::string& context) const {
    ZoneType type = ZoneType::FARM;
    if (!zone_type_from_name(name, type)) {
        throw MapParseError(context + ": tipo de zona desconocido '" + name + "'");
    }

    return type;
}

EntityKind MapParser::parse_entity_kind(const std::string& name, const std::string& context) const {
    EntityKind kind = EntityKind::NPC;
    if (!entity_kind_from_name(name, kind)) {
        throw MapParseError(context + ": tipo de entidad desconocido '" + name + "'");
    }

    return kind;
}

TileLayer MapParser::parse_tile_layer(const std::string& name, const std::string& context) const {
    TileLayer layer = TileLayer::BACKGROUND;
    if (name.empty()) {
        return layer;
    }

    if (!tile_layer_from_name(name, layer)) {
        throw MapParseError(context + ": capa de tile desconocida '" + name +
                            "' (validas: ground, object)");
    }

    return layer;
}

void MapParser::parse_palette(const toml::table& root, std::vector<Tile>& palette,
                              std::map<std::string, uint16_t>& index_by_glyph,
                              const std::string& context) const {
    const toml::array* entries = root["palette"].as_array();
    if (entries == nullptr) {
        throw MapParseError(context + ": falta la clave 'palette' (paleta de tiles del mapa)");
    }

    if (entries->size() > MAX_PALETTE_SIZE) {
        throw MapParseError(context + ": la paleta tiene " + std::to_string(entries->size()) +
                            " tiles pero el maximo es " + std::to_string(MAX_PALETTE_SIZE));
    }

    if (entries->size() == 0) {
        throw MapParseError(context + ": la paleta de tiles no puede estar vacia");
    }

    std::map<std::string, uint16_t> index_by_id;

    for (std::size_t i = 0; i < entries->size(); ++i) {
        const toml::table* entry = (*entries)[i].as_table();
        if (entry == nullptr) {
            throw MapParseError(context + ": el tile " + std::to_string(i) +
                                " de la paleta debe ser una tabla");
        }

        const std::string tile_context = context + " tile " + std::to_string(i);

        const std::string glyph = require_string(*entry, "char", tile_context);
        if (glyph.size() != GLYPH_WIDTH) {
            throw MapParseError(tile_context + ": 'char' debe tener " +
                                std::to_string(GLYPH_WIDTH) + " caracteres");
        }

        if (glyph == EMPTY_GLYPH) {
            throw MapParseError(tile_context +
                                ": 'char' no puede ser solo espacios (marca una celda vacia)");
        }

        const std::string id = require_string(*entry, "id", tile_context);
        if (id.empty()) {
            throw MapParseError(tile_context + ": 'id' no puede estar vacio");
        }

        if (index_by_glyph.find(glyph) != index_by_glyph.end()) {
            throw MapParseError(tile_context + ": el char '" + glyph + "' ya lo usa otro tile");
        }

        if (index_by_id.find(id) != index_by_id.end()) {
            throw MapParseError(tile_context + ": el id '" + id + "' ya lo usa otro tile");
        }

        Tile def;
        def.id = id;
        def.layer = parse_tile_layer(optional_string(*entry, "layer"), tile_context);
        def.is_solid = optional_bool(*entry, "solid", tile_context);
        def.asset_path = optional_string(*entry, "asset_path");
        def.glyph = glyph;
        def.footprint_w = optional_footprint(*entry, "footprint_w", tile_context);
        def.footprint_h = optional_footprint(*entry, "footprint_h", tile_context);

        const bool has_footprint =
                def.layer == TileLayer::DECORATION || def.layer == TileLayer::FOREGROUND;
        if ((def.footprint_w > 1 || def.footprint_h > 1) && !has_footprint) {
            throw MapParseError(tile_context +
                                ": solo los tiles de capa 'decoration' u 'object' pueden tener "
                                "huella mayor a 1x1");
        }

        index_by_glyph[glyph] = static_cast<uint16_t>(palette.size());
        index_by_id[id] = static_cast<uint16_t>(palette.size());
        palette.push_back(def);
    }
}

void MapParser::parse_layer(const toml::table& zone_node, const std::string& key, TileLayer layer,
                            Zone& zone, const std::map<std::string, uint16_t>& index_by_glyph,
                            const std::string& context) const {
    if (layer != TileLayer::BACKGROUND && zone_node.get(key) == nullptr) {
        return;
    }

    const toml::array* rows = zone_node[key].as_array();
    if (rows == nullptr) {
        throw MapParseError(context + ": falta la clave '" + key + "' (array de filas)");
    }

    if (rows->size() != zone.height()) {
        throw MapParseError(
                context + ": '" + key + "' tiene " + std::to_string(rows->size()) +
                " filas pero el mapa declaro height = " + std::to_string(zone.height()));
    }

    for (std::size_t row_index = 0; row_index < rows->size(); ++row_index) {
        auto row = (*rows)[row_index].value<std::string>();
        if (!row) {
            throw MapParseError(context + ": la fila " + std::to_string(row_index) + " de '" + key +
                                "' debe ser un texto");
        }

        // Cada celda ocupa GLYPH_WIDTH caracteres de la fila
        if (row->size() != std::size_t(zone.width()) * GLYPH_WIDTH) {
            throw MapParseError(
                    context + ": la fila " + std::to_string(row_index) + " de '" + key +
                    "' tiene " + std::to_string(row->size()) +
                    " chars pero el mapa declaro width = " + std::to_string(zone.width()) + " (" +
                    std::to_string(GLYPH_WIDTH) + " chars por celda)");
        }

        for (std::size_t column_index = 0; column_index < zone.width(); ++column_index) {
            const std::string glyph = row->substr(column_index * GLYPH_WIDTH, GLYPH_WIDTH);
            const std::string position = "en '" + key + "', fila " + std::to_string(row_index) +
                                         ", columna " + std::to_string(column_index);
            const uint16_t x = static_cast<uint16_t>(column_index);
            const uint16_t y = static_cast<uint16_t>(row_index);

            if (glyph == EMPTY_GLYPH) {
                if (layer == TileLayer::BACKGROUND) {
                    throw MapParseError(context + ": celda vacia " + position +
                                        " (el fondo siempre lleva tile)");
                }
                // La celda ya vale NO_TILE. clear_tile borraria el objeto que la cubre.
                continue;
            }

            auto tile = index_by_glyph.find(glyph);
            if (tile == index_by_glyph.end()) {
                throw MapParseError(context + ": char de tile desconocido '" + glyph + "' " +
                                    position);
            }

            const Tile& def = zone.palette()[tile->second];
            if (def.layer != layer) {
                throw MapParseError(context + ": el tile '" + def.id + "' es de capa '" +
                                    tile_layer_name(def.layer) + "' y no puede ir " + position);
            }

            // set_tile reemplazaria en silencio lo que el objeto pise: en el .toml es un error.
            if (layer == TileLayer::DECORATION || layer == TileLayer::FOREGROUND) {
                if (x + def.footprint_w > zone.width() || y + def.footprint_h > zone.height()) {
                    throw MapParseError(context + ": el objeto '" + def.id + "' " + position +
                                        " sale de la zona");
                }

                for (uint16_t cell_y = y; cell_y < y + def.footprint_h; ++cell_y) {
                    for (uint16_t cell_x = x; cell_x < x + def.footprint_w; ++cell_x) {
                        uint16_t anchor_x = 0;
                        uint16_t anchor_y = 0;
                        if (zone.object_covers(cell_x, cell_y, anchor_x, anchor_y, layer)) {
                            throw MapParseError(context + ": el objeto '" + def.id + "' " +
                                                position + " se pisa con el objeto en (" +
                                                std::to_string(anchor_x) + ", " +
                                                std::to_string(anchor_y) + ")");
                        }
                    }
                }
            }

            zone.set_tile(x, y, layer, tile->second);
        }
    }
}

EntitySpawn MapParser::parse_entity(const toml::table& entity_node,
                                    const std::string& context) const {
    const std::string kind_name = require_string(entity_node, "kind", context);
    const EntityKind kind = parse_entity_kind(kind_name, context);

    EntitySpawn entity{};
    entity.kind = kind;
    entity.x = require_float(entity_node, "x", context);
    entity.y = require_float(entity_node, "y", context);
    entity.target_zone = 0;
    entity.target_x = 0.0f;
    entity.target_y = 0.0f;
    entity.label = optional_string(entity_node, "label");
    entity.asset_path = optional_string(entity_node, "asset_path");

    if (kind == EntityKind::PORTAL) {
        entity.target_zone = checked_id(require_int(entity_node, "target_zone", context),
                                        "target_zone", context);
        entity.target_x = require_float(entity_node, "target_x", context);
        entity.target_y = require_float(entity_node, "target_y", context);
    }

    return entity;
}

void MapParser::parse_entities(const toml::table& zone_node, Zone& zone,
                               const std::string& context) const {
    const toml::array* entities = zone_node["entities"].as_array();

    if (entities == nullptr) {
        return;
    }

    for (std::size_t i = 0; i < entities->size(); ++i) {
        const toml::table* entity_node = (*entities)[i].as_table();
        if (entity_node == nullptr) {
            throw MapParseError(context + ": la entidad " + std::to_string(i) +
                                " debe ser una tabla");
        }
        zone.add_entity(parse_entity(*entity_node, context + " entidad " + std::to_string(i)));
    }
}

Zone MapParser::parse_zone(const toml::table& zone_node, std::size_t zone_index,
                           const std::vector<Tile>& palette,
                           const std::map<std::string, uint16_t>& index_by_glyph) const {
    const std::string context = "zona " + std::to_string(zone_index);

    const uint16_t id = checked_id(require_int(zone_node, "id", context), "id", context);
    const ZoneType type = parse_zone_type(require_string(zone_node, "type", context), context);
    const uint16_t width =
            checked_dimension(require_int(zone_node, "width", context), "width", context);
    const uint16_t height =
            checked_dimension(require_int(zone_node, "height", context), "height", context);

    // 'level' es obligatorio en las zonas dungeon (0 = entrada); para el resto se ignora.
    uint8_t level = 0;
    const toml::node* level_node = zone_node.get("level");
    if (type == ZoneType::DUNGEON && level_node == nullptr) {
        throw MapParseError(context + ": las zonas dungeon requieren 'level'");
    }

    if (type == ZoneType::DUNGEON) {
        auto raw_level = level_node->value<int64_t>();
        if (!raw_level || *raw_level < 0 || *raw_level > 255) {
            throw MapParseError(context + ": 'level' debe ser un entero entre 0 y 255");
        }
        level = static_cast<uint8_t>(*raw_level);
    }

    Zone zone(id, type, level, width, height);
    zone.set_palette(palette);
    parse_layer(zone_node, "ground", TileLayer::BACKGROUND, zone, index_by_glyph, context);
    parse_layer(zone_node, "walls", TileLayer::WALL, zone, index_by_glyph, context);
    parse_layer(zone_node, "decorations", TileLayer::DECORATION, zone, index_by_glyph, context);
    parse_layer(zone_node, "objects", TileLayer::FOREGROUND, zone, index_by_glyph, context);
    parse_entities(zone_node, zone, context);
    return zone;
}

Map MapParser::load(const std::string& path) {
    toml::table root;
    try {
        root = toml::parse_file(path);
    } catch (const toml::parse_error& err) {
        throw MapParseError(path + ": TOML invalido: " + std::string(err.description()));
    }

    const std::string name = optional_string(root, "name");

    std::vector<Tile> palette;
    std::map<std::string, uint16_t> index_by_glyph;
    parse_palette(root, palette, index_by_glyph, path);

    Map map(name.empty() ? "sin nombre" : name);
    map.set_palette(palette);

    const toml::array* zones = root["zones"].as_array();

    if (zones == nullptr) {
        throw MapParseError(path + ": falta la clave 'zones' (array de zonas)");
    }

    for (std::size_t i = 0; i < zones->size(); ++i) {
        const toml::table* zone_node = (*zones)[i].as_table();
        if (zone_node == nullptr) {
            throw MapParseError(path + ": la zona " + std::to_string(i) + " debe ser una tabla");
        }
        map.add_zone(parse_zone(*zone_node, i, palette, index_by_glyph));
    }
    return map;
}
