#ifndef TILE_POS_H
#define TILE_POS_H

#include <compare>
#include <cstdint>

// Coordenada entera de celda, para indexar la grilla de las zonas.
// Aparte de Position (float, movimiento continuo de jugadores y enemigos)

struct TilePos {
    uint16_t x = 0;
    uint16_t y = 0;

    // Defaulteado: compara primero x y despues y, en ese orden. Es lo que
    // necesita std::map como clave, y de paso regala == y el resto de las
    // comparaciones sin escribirlas.
    TilePos(uint16_t x, uint16_t y): x(x), y(y) {}
    auto operator<=>(const TilePos&) const = default;
};

#endif
