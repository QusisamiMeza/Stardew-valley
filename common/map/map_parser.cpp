#include "map_parser.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

const std::map<char, TileType> TILE_LEGEND = {
        {'.', TileType::GRASS}, {',', TileType::DIRT},  {'-', TileType::PATH},
        {'s', TileType::SAND},  {'~', TileType::WATER}, {'=', TileType::FLOOR},
        {'#', TileType::WALL},  {'*', TileType::ROCK},  {'T', TileType::TREE},
        {'F', TileType::FENCE},
};

const std::map<std::string, ZoneType> ZONE_TYPE_NAMES = {
        {"farm", ZoneType::FARM},
        {"town", ZoneType::TOWN},
        {"dungeon", ZoneType::DUNGEON},
};

const std::map<std::string, EntityKind> ENTITY_KIND_NAMES = {
        {"bed", EntityKind::BED},
        {"spawn", EntityKind::SPAWN_POINT},
        {"portal", EntityKind::PORTAL},
        {"npc", EntityKind::NPC},
};

MapParseError::MapParseError(const std::string& message): std::runtime_error(message) {}

MapParser::MapParser() {}

int64_t MapParser::require_int(const toml::table& node, const std::string& key, const std::string& context) const {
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

float MapParser::require_float(const toml::table& node, const std::string& key, const std::string& context) const {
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

std::string MapParser::require_string(const toml::table& node, const std::string& key, const std::string& context) const {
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

uint16_t MapParser::checked_dimension(int64_t raw, const std::string& key, const std::string& context) const {
    if (raw <= 0 || raw > 4096) {
        throw MapParseError(context + ": '" + key + "' debe estar entre 1 y 4096");
    }

    return static_cast<uint16_t>(raw);
}

uint16_t MapParser::checked_id(int64_t raw, const std::string& key, const std::string& context) const {
    if (raw < 0 || raw > 65535) {
        throw MapParseError(context + ": '" + key + "' debe estar entre 0 y 65535");
    }

    return static_cast<uint16_t>(raw);
}

ZoneType MapParser::parse_zone_type(const std::string& name, const std::string& context) const {
    auto it = ZONE_TYPE_NAMES.find(name);
    if (it == ZONE_TYPE_NAMES.end()) {
        throw MapParseError(context + ": tipo de zona desconocido '" + name + "'");
    }

    return it->second;
}

EntityKind MapParser::parse_entity_kind(const std::string& name, const std::string& context) const {
    auto it = ENTITY_KIND_NAMES.find(name);
    if (it == ENTITY_KIND_NAMES.end()) {
        throw MapParseError(context + ": tipo de entidad desconocido '" + name + "'");
    }

    return it->second;
}

void MapParser::parse_tiles(const toml::table& zone_node, Zone& zone, const std::string& context) const {
    const toml::array* rows = zone_node["tiles"].as_array();
    if (rows == nullptr) {
        throw MapParseError(context + ": falta la clave 'tiles' (array de filas)");
    }

    if (rows->size() != zone.height()) {
        throw MapParseError(context + ": 'tiles' tiene " + std::to_string(rows->size()) + " filas pero el mapa declaro height = " + std::to_string(zone.height()));
    }

    for (std::size_t row_index = 0; row_index < rows->size(); ++row_index) {
        auto row = (*rows)[row_index].value<std::string>();
        if (!row) {
            throw MapParseError(context + ": la fila " + std::to_string(row_index) + " debe ser un texto");
        }

        if (row->size() != zone.width()) {
            throw MapParseError(context + ": la fila " + std::to_string(row_index) + " tiene " +
                                std::to_string(row->size()) + " chars pero el mapa declaro width = " +
                                std::to_string(zone.width()));
        }
        
        for (std::size_t column_index = 0; column_index < row->size(); ++column_index) {
            auto tile = TILE_LEGEND.find((*row)[column_index]);
            if (tile == TILE_LEGEND.end()) {
                throw MapParseError(context + ": char de tile desconocido '" +
                                    std::string(1, (*row)[column_index]) + "' en la fila " +
                                    std::to_string(row_index) + ", columna " + std::to_string(column_index));
            }
            zone.set_tile(static_cast<uint16_t>(column_index), static_cast<uint16_t>(row_index), tile->second);
        }
    }
}

EntitySpawn MapParser::parse_entity(const toml::table& entity_node, const std::string& context) const {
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

    if (kind == EntityKind::PORTAL) {
        entity.target_zone = checked_id(require_int(entity_node, "target_zone", context), "target_zone", context);
        entity.target_x = require_float(entity_node, "target_x", context);
        entity.target_y = require_float(entity_node, "target_y", context);
    }
    return entity;
}

void MapParser::parse_entities(const toml::table& zone_node, Zone& zone, const std::string& context) const {
    const toml::array* entities = zone_node["entities"].as_array();
    if (entities == nullptr) {
        return;
    }
    for (std::size_t i = 0; i < entities->size(); ++i) {
        const toml::table* entity_node = (*entities)[i].as_table();
        if (entity_node == nullptr) {
            throw MapParseError(context + ": la entidad " + std::to_string(i) + " debe ser una tabla");
        }
        zone.add_entity(parse_entity(*entity_node, context + " entidad " + std::to_string(i)));
    }
}

Zone MapParser::parse_zone(const toml::table& zone_node, std::size_t zone_index) const {
    const std::string context = "zona " + std::to_string(zone_index);

    const uint16_t id = checked_id(require_int(zone_node, "id", context), "id", context);
    const ZoneType type = parse_zone_type(require_string(zone_node, "type", context), context);
    const uint16_t width = checked_dimension(require_int(zone_node, "width", context), "width", context);
    const uint16_t height = checked_dimension(require_int(zone_node, "height", context), "height", context);

    // 'level' solo aplica a las zonas dungeon; para el resto se ignora.
    uint8_t level = 0;
    const toml::node* level_node = zone_node.get("level");
    if (level_node != nullptr) {
        auto raw_level = level_node->value<int64_t>();
        if (!raw_level || *raw_level < 0 || *raw_level > 255) {
            throw MapParseError(context + ": 'level' debe ser un entero entre 0 y 255");
        }
        level = static_cast<uint8_t>(*raw_level);
    }

    Zone zone(id, type, level, width, height);
    parse_tiles(zone_node, zone, context);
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

    const toml::array* zones = root["zones"].as_array();
    if (zones == nullptr) {
        throw MapParseError(path + ": falta la clave 'zones' (array de zonas)");
    }

    const std::string name = optional_string(root, "name");
    Map map(name.empty() ? "sin nombre" : name);

    for (std::size_t i = 0; i < zones->size(); ++i) {
        const toml::table* zone_node = (*zones)[i].as_table();
        if (zone_node == nullptr) {
            throw MapParseError(path + ": la zona " + std::to_string(i) + " debe ser una tabla");
        }
        map.add_zone(parse_zone(*zone_node, i));
    }
    return map;
}
