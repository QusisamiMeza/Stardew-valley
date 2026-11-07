#ifndef TILE_CROP_SNAPSHOT_H
#define TILE_CROP_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct TileCropSnapshot {
    uint16_t tile_x;
    uint16_t tile_y;
    CropType crop_type;
    uint8_t growth_percent;
    bool is_tilled;
    bool is_watered;
    bool needs_water;
};

#endif  // TILE_CROP_SNAPSHOT_H
