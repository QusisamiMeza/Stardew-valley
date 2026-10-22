#ifndef MAP_WRITER_H
#define MAP_WRITER_H

#include <stdexcept>
#include <string>

#include "map.h"

// Excepción lanzada ante errores de escritura o serialización del mapa.
class MapWriteError : public std::runtime_error {
public:
    explicit MapWriteError(const std::string& message);
};

// Serializador de mapas a formato TOML.
class MapWriter {
public:
    MapWriter();

    // Escribe el mapa en un archivo .toml. Lanza MapWriteError si falla.
    void write(const Map& map, const std::string& path) const;

    // Serializa el mapa a una cadena con formato TOML.
    std::string write_to_string(const Map& map) const;

    MapWriter(const MapWriter&) = delete;
    MapWriter& operator=(const MapWriter&) = delete;
};

#endif  // MAP_WRITER_H