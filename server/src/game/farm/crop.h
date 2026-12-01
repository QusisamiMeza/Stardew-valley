#ifndef CROP_H
#define CROP_H

#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../config/game_data.h"

struct CropProgress {
    uint8_t days_growing = 0;
    uint8_t late_waterings = 0;
    uint8_t days_ready = 0;
};

class Crop {
public:
    // Un cultivo recien plantado, en ese minuto del dia.
    Crop(const CropData& data, uint16_t planted_at);
    // Uno que ya venia creciendo (restaurado de un save).
    Crop(const CropData& data, const CropProgress& progress);

    Crop(CropData&&, uint16_t) = delete;
    Crop(CropData&&, const CropProgress&) = delete;

    CropType get_type() const;
    const CropData& get_data() const;
    uint8_t get_days_growing() const;
    uint8_t get_late_waterings() const;
    uint8_t get_days_ready() const;

    bool is_ready() const;
    uint8_t growth_percent() const;
    bool needs_water(uint16_t elapsed_minutes, uint8_t waterings_today) const;
    void on_watered(uint16_t elapsed_minutes, uint8_t watering_index);

    // Cierra el dia del cultivo. Devuelve true si sumo un dia de crecimiento.
    bool advance_day(uint8_t waterings_today);

    // Cosecha el cultivo. Devuelve true si rebrota (frutilla) o false si debe quitarse.
    bool harvest();

    Quality product_quality(uint8_t luck_roll) const;

private:
    const CropData* data;
    CropProgress progress;
    // Minuto del dia en que se planto, para no cobrarle los riegos que pedia
    // antes de existir. Vale 0 desde el dia siguiente. No va al save porque el
    // reloj tampoco: al recargar, el dia vuelve a empezar y lo tiene entero.
    uint16_t planted_at;

    bool was_watered_enough(uint8_t waterings_today) const;

    uint8_t watering_window(uint16_t elapsed_minutes) const;

    bool is_watering_late(uint16_t elapsed_minutes, uint8_t watering_index) const;

    // Los riegos que no llegaron y ya estaban vencidos al cerrar el dia.
    uint8_t missing_waterings(uint8_t waterings_today) const;
    static uint8_t add_saturating(uint8_t current, uint8_t amount);
};

#endif  // CROP_H
