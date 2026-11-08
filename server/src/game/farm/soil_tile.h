#ifndef SOIL_TILE_H
#define SOIL_TILE_H

#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"

#include "crop.h"

// Una celda de tierra tratada de la granja.
// No lleva un campo is_tilled: estar adentro de la Farm es estar arada.
struct SoilTile {
    CropType crop = CropType::NONE;

    uint8_t days_growing = 0;
    uint8_t waterings_today = 0;

    // La tierra se ve mojada si la regaron al menos una vez en el dia.
    bool is_watered() const { return waterings_today > 0; }

    bool needs_water(const CropData* data, uint16_t elapsed_minutes) const {
        if (data == nullptr) {
            return waterings_today == 0;
        }

        if (data->is_ready(days_growing)) {
            return false;
        }
        return data->needs_water_at(elapsed_minutes, waterings_today);
    }

    bool water(const CropData* data, uint16_t elapsed_minutes) {
        if (!needs_water(data, elapsed_minutes)) {
            return false;
        }
        waterings_today += 1;
        return true;
    }
    // Progreso para el snapshot, de 0 a 100. Tierra sin plantar va en cero.
    uint8_t growth_percent(const CropData* data) const {
        return data == nullptr ? 0 : data->growth_percent(days_growing);
    }

    void plant(CropType new_crop) {
        crop = new_crop;
        days_growing = 0;
    }

    // Devuelve true si la planta sumo un dia de crecimiento.
    bool advance_day(const CropData* data) {
        const bool grew = data != nullptr && !data->is_ready(days_growing) &&
                          data->was_watered_enough(waterings_today);
        if (grew) {
            days_growing += 1;
        }

        waterings_today = 0;

        return grew;
    }
};

#endif  // SOIL_TILE_H
