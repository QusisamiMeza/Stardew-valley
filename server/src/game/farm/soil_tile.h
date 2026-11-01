#ifndef SOIL_TILE_H
#define SOIL_TILE_H

#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"

// Una celda de tierra tratada de la granja.
// No lleva un campo is_tilled: estar adentro de la Farm es estar arada.
struct SoilTile {
    bool is_watered = false;
    CropType crop = CropType::NONE;
    uint8_t growth_stage = 0;
};

#endif  // SOIL_TILE_H
