#ifndef MAP_PARSER_H
#define MAP_PARSER_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <toml++/toml.hpp>

#include "map.h"


// Excepción lanzada cuando el archivo .toml no existe, es inválido o no respeta el esquema.
class MapParseError: public std::runtime_error {
public:
    explicit MapParseError(const std::string& message);
};

// Parser de mapas en formato TOML.
class MapParser {
public:
    MapParser();

    // Carga un mapa desde un archivo .toml. Lanza MapParseError si falla.
    Map load(const std::string& path);

    MapParser(const MapParser&) = delete;
    MapParser& operator=(const MapParser&) = delete;

private:
    // Extrae un entero obligatorio de un nodo TOML.
    int64_t require_int(const toml::table& node, const std::string& key,
                        const std::string& context) const;

    // Extrae un número flotante obligatorio de un nodo TOML.
    float require_float(const toml::table& node, const std::string& key,
                        const std::string& context) const;

    // Extrae una cadena obligatoria de un nodo TOML.
    std::string require_string(const toml::table& node, const std::string& key,
                               const std::string& context) const;

    // Obtiene una cadena opcional de un nodo TOML (retorna texto vacío si no existe).
    std::string optional_string(const toml::table& node, const std::string& key) const;

    // Obtiene un valor booleano opcional de un nodo TOML.
    bool optional_bool(const toml::table& node, const std::string& key,
                       const std::string& context) const;

    // Obtiene el lado opcional de una huella (1 si no existe) y valida su rango.
    uint8_t optional_footprint(const toml::table& node, const std::string& key,
                               const std::string& context) const;

    // Valida que una dimensión de la grilla esté en el rango permitido.
    uint16_t checked_dimension(int64_t raw, const std::string& key,
                               const std::string& context) const;

    // Valida que un identificador numérico sea válido.
    uint16_t checked_id(int64_t raw, const std::string& key, const std::string& context) const;

    // Convierte el nombre de un tipo de zona a su enum ZoneType.
    ZoneType parse_zone_type(const std::string& name, const std::string& context) const;

    // Convierte el nombre de un tipo de entidad a su enum EntityKind.
    EntityKind parse_entity_kind(const std::string& name, const std::string& context) const;

    // Convierte el nombre de una capa a su enum TileLayer.
    TileLayer parse_tile_layer(const std::string& name, const std::string& context) const;

    // Parsea y valida la paleta completa de celdas del mapa.
    void parse_palette(const toml::table& root, std::vector<Tile>& palette,
                       std::map<std::string, uint16_t>& index_by_glyph,
                       const std::string& context) const;

    // Parsea la grilla de símbolos de la clave indicada y asigna los índices de
    // celdas a esa capa de la zona.
    void parse_layer(const toml::table& zone_node, const std::string& key, TileLayer layer,
                     Zone& zone, const std::map<std::string, uint16_t>& index_by_glyph,
                     const std::string& context) const;

    // Parsea y retorna los datos de una entidad individual.
    EntitySpawn parse_entity(const toml::table& entity_node, const std::string& context) const;

    // Parsea y agrega la lista de entidades a la zona correspondiente.
    void parse_entities(const toml::table& zone_node, Zone& zone, const std::string& context) const;

    // Parsea y construye una zona completa con sus celdas y entidades.
    Zone parse_zone(const toml::table& zone_node, std::size_t zone_index,
                    const std::vector<Tile>& palette,
                    const std::map<std::string, uint16_t>& index_by_glyph) const;
};

#endif  // MAP_PARSER_H
