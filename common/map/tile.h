#ifndef TILE_H
#define TILE_H

#include <cstddef>
#include <cstdint>
#include <string>

// Capa visual y lógica de una celda.
enum class TileLayer : uint8_t {
    GROUND = 0,
    OBJECT,
    ENTITY,
};

struct Tile {
    std::string id;
    TileLayer layer = TileLayer::GROUND;
    bool is_solid = false;
    std::string asset_path;
    char glyph = '\0';
};

// Retorna la celda por defecto (suelo transitable).
Tile default_tile_def();

// Tamaño máximo permitido para la paleta de celdas.
constexpr std::size_t MAX_PALETTE_SIZE = 65536;

// Retorna el nombre en texto de una capa de celda.
const char* tile_layer_name(TileLayer layer);

// Determina la capa de celda a partir de su nombre. Retorna false si no es válida.
bool tile_layer_from_name(const std::string& name, TileLayer& layer);

#endif  // TILE_H
