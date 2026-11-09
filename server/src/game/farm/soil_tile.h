#ifndef SOIL_TILE_H
#define SOIL_TILE_H

#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"

#include "crop.h"
#include "quality.h"
// TODO: Pasar SoilTile a clase
//  Una celda de tierra tratada de la granja.
//  No lleva un campo is_tilled: estar adentro de la Farm es estar arada.
struct SoilTile {
    CropType crop = CropType::NONE;

    uint8_t days_growing = 0;
    uint8_t waterings_today = 0;
    // Calculamos la calidad del producto final con estos dos campos
    uint8_t late_waterings = 0;
    uint8_t days_ready = 0;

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
        if (data != nullptr && data->is_watering_late(elapsed_minutes, waterings_today)) {
            late_waterings = add_saturating(late_waterings, 1);
        }

        waterings_today += 1;
        return true;
    }
    // Progreso para el snapshot, de 0 a 100. Tierra sin plantar va en cero.
    uint8_t growth_percent(const CropData* data) const {
        return data == nullptr ? 0 : data->growth_percent(days_growing);
    }

    // La calidad con la que sale el producto de esta celda.
    Quality product_quality(uint8_t luck_roll) const {
        return quality::from_debt(quality::debt_of(late_waterings, days_ready), luck_roll);
    }

    void plant(CropType new_crop) {
        crop = new_crop;
        days_growing = 0;
        clear_penalties();
    }

    // Cosecha la celda y la deja vacía o lista para rebrotar (frutilla)
    void harvest(const CropData* data) {
        // El cuidado de la fruta que se levanta no cuenta para la siguiente:
        // la frutilla que rebrota arranca su ciclo con la hoja limpia.
        clear_penalties();

        if (data == nullptr || data->regrow_days == 0) {
            crop = CropType::NONE;
            days_growing = 0;
            return;
        }

        days_growing = static_cast<uint8_t>(data->days_to_harvest - data->regrow_days);
    }

    // Devuelve true si la planta sumo un dia de crecimiento.
    bool advance_day(const CropData* data) {
        if (data == nullptr) {
            waterings_today = 0;
            return false;
        }

        bool was_ready = data->is_ready(days_growing);
        bool grew = !was_ready && data->was_watered_enough(waterings_today);

        if (grew) {
            days_growing += 1;
            late_waterings = add_saturating(late_waterings, missing_waterings(*data));
        }

        if (was_ready) {
            days_ready = add_saturating(days_ready, 1);
        }

        waterings_today = 0;

        return grew;
    }

    bool is_ready(const CropData* data) const {
        return data != nullptr && data->is_ready(days_growing);
    }

private:
    void clear_penalties() {
        late_waterings = 0;
        days_ready = 0;
    }

    uint8_t missing_waterings(const CropData& data) const {
        if (waterings_today >= data.waterings_per_day) {
            return 0;
        }
        return static_cast<uint8_t>(data.waterings_per_day - waterings_today);
    }

    // Suma saturando
    static uint8_t add_saturating(uint8_t current, uint8_t amount) {
        const unsigned total = static_cast<unsigned>(current) + amount;
        return total > UINT8_MAX ? UINT8_MAX : static_cast<uint8_t>(total);
    }
};

#endif  // SOIL_TILE_H
