#ifndef TOML_READER_H
#define TOML_READER_H

#include <cstdint>
#include <stdexcept>
#include <string>

#include <toml++/toml.hpp>

#include "../../../common/protocol/protocol_enums.h"

// Excepción lanzada cuando un archivo .toml del servidor no existe, está mal
// formado o contiene valores inválidos.
class GameConfigParseError: public std::runtime_error {
public:
    explicit GameConfigParseError(const std::string& message);
};

// Lectura validada de valores TOML, compartida por los parsers del servidor
// (configuracion y datos del juego). Cada metodo recibe el contexto
// ("player.life", "minerals.gold.hits"...) para que el error diga que clave fallo.
class TomlReader {
public:
    TomlReader() = default;

    // Abre y parsea un archivo. Falla si no existe, no es un archivo regular
    // o no es TOML valido. `description` nombra el archivo en el mensaje.
    toml::table read_file(const std::string& path, const std::string& description) const;

    // Devuelve la seccion `name` de la raiz, o nullptr si no esta. Falla si no es una tabla.
    const toml::table* section(const toml::table& root, const std::string& name) const;

    // El nodo como tabla. Falla si no lo es.
    const toml::table& table(const toml::node& node, const std::string& context) const;

    uint16_t positive_uint16(const toml::node& node, const std::string& context) const;
    // Como positive_uint16, pero acepta 0 (un costo de energia nulo es valido).
    uint16_t uint16(const toml::node& node, const std::string& context) const;
    uint8_t positive_uint8(const toml::node& node, const std::string& context) const;
    // Como positive_uint8, pero acepta 0 (dias de rebrote nulos: no rebrota).
    uint8_t uint8(const toml::node& node, const std::string& context) const;
    bool boolean(const toml::node& node, const std::string& context) const;
    // Entero entre 0 y 100.
    uint8_t percent(const toml::node& node, const std::string& context) const;
    // Velocidades y duraciones: numero mayor que 0 y hasta max, entero o con decimales.
    float positive_float(const toml::node& node, const std::string& context, double max) const;
    uint32_t price(const toml::node& node, const std::string& context) const;

    // Nombre de un item ("coal", "strawberry_seed"...) a su ItemType.
    ItemType item_type(const std::string& name, const std::string& context) const;

    TomlReader(const TomlReader&) = delete;
    TomlReader& operator=(const TomlReader&) = delete;

private:
    // Entero entre min y max, o error con el contexto.
    int64_t integer_in_range(const toml::node& node, const std::string& context, int64_t min,
                             int64_t max) const;
};

#endif  // TOML_READER_H
