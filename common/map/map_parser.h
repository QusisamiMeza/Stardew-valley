#ifndef MAP_PARSER_H
#define MAP_PARSER_H

#include <toml++/toml.hpp>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "map.h"

// Error de archivo de mapa: no existe, el TOML esta roto o el esquema no es
// el esperado. El mensaje describe que falla y donde.
class MapParseError : public std::runtime_error {
public:
    explicit MapParseError(const std::string& message);
};

// Lee un archivo .toml y lo convierte en un Map. El parser es la unica
// frontera con el formato en disco: si el formato cambia, no se toca el
// modelo (map.h) ni el server.
class MapParser {
public:
    MapParser();

    // Lanza MapParseError si el archivo no se puede leer o parsear.
    Map load(const std::string& path);

    MapParser(const MapParser&) = delete;
    MapParser& operator=(const MapParser&) = delete;

private:
    int64_t require_int(const toml::table& node, const std::string& key, const std::string& context) const;
    float require_float(const toml::table& node, const std::string& key, const std::string& context) const;
    std::string require_string(const toml::table& node, const std::string& key, const std::string& context) const;
    std::string optional_string(const toml::table& node, const std::string& key) const;

    uint16_t checked_dimension(int64_t raw, const std::string& key, const std::string& context) const;
    uint16_t checked_id(int64_t raw, const std::string& key, const std::string& context) const;

    ZoneType parse_zone_type(const std::string& name, const std::string& context) const;
    EntityKind parse_entity_kind(const std::string& name, const std::string& context) const;

    void parse_tiles(const toml::table& zone_node, Zone& zone, const std::string& context) const;
    EntitySpawn parse_entity(const toml::table& entity_node, const std::string& context) const;
    void parse_entities(const toml::table& zone_node, Zone& zone, const std::string& context) const;
    Zone parse_zone(const toml::table& zone_node, std::size_t zone_index) const;
};

#endif  // MAP_PARSER_H
