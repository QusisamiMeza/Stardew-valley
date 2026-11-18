#ifndef TILE_H
#define TILE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

// Capa visual y lógica de una celda.
enum class TileLayer : uint8_t {
    BACKGROUND = 0,
    WALL,
    DECORATION,
    FOREGROUND,
    LAYER_COUNT,
};

// Índice reservado para una celda vacía. Solo es válido en WALL, DECORATION y FOREGROUND.
constexpr uint16_t NO_TILE = 0xFFFF;

// Cantidad de caracteres de cada glifo: cada celda ocupa GLYPH_WIDTH caracteres en las filas del
// .toml.
constexpr std::size_t GLYPH_WIDTH = 2;

// Glifo de celda vacía en las filas del .toml. No puede usarse como glifo de paleta.
constexpr std::string_view EMPTY_GLYPH = "  ";

// Tamaño máximo (en celdas) de cada lado del footprint de un objeto.
constexpr uint8_t MAX_FOOTPRINT = 255;

struct Tile {
    std::string id;
    TileLayer layer = TileLayer::BACKGROUND;
    bool is_solid = false;
    std::string asset_path;
    std::string glyph;
    // Celdas que ocupa y bloquea el objeto, a partir de su ancla (celda superior izquierda).
    // Cada lado vale al menos 1. Mayor a 1x1 solo es válido en FOREGROUND.
    uint8_t footprint_w = 1;
    uint8_t footprint_h = 1;
};

// Retorna la celda por defecto (suelo transitable).
Tile default_tile_def();

// Tamaño máximo permitido para la paleta de celdas (el índice NO_TILE queda reservado).
constexpr std::size_t MAX_PALETTE_SIZE = 65535;

// Retorna el nombre en texto de una capa de celda.
const char* tile_layer_name(TileLayer layer);

// Determina la capa de celda a partir de su nombre. Retorna false si no es válida.
bool tile_layer_from_name(const std::string& name, TileLayer& layer);

#endif  // TILE_H
