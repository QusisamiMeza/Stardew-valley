#ifndef SOIL_TILE_H
#define SOIL_TILE_H

#include <cstdint>
#include <optional>

#include "../../../../common/protocol/protocol_enums.h"
#include "../utils/tile_pos.h"
#include "persistence/game_save.h"

#include "crop.h"

class CropCatalog;

// Una celda de tierra tratada de la granja.
// No lleva un campo is_tilled: estar adentro de la Farm es estar arada.
class SoilTile {
public:
    SoilTile() = default;
    SoilTile(std::optional<Crop> crop, uint8_t waterings_today);

    // `crops` resuelve el tipo guardado a su fila: el Crop apunta a ella.
    static SoilTile from_save(const FarmTileSave& save, const CropCatalog& crops);
    FarmTileSave to_save(TilePos pos) const;

    // La tierra se ve mojada si la regaron al menos una vez en el dia.
    bool is_watered() const;
    bool has_crop() const;
    CropType crop_type() const;
    const std::optional<Crop>& get_crop() const;
    uint8_t get_waterings_today() const;

    bool needs_water(uint16_t elapsed_minutes) const;
    bool water(uint16_t elapsed_minutes);

    // Cumple la cuota de riego del dia (cheat).
    void water_fully();

    // Planta un cultivo nuevo en ese minuto del dia. `data` es la fila del
    // CropCatalog: tiene que vivir mas que la celda.
    void plant(const CropData& data, uint16_t elapsed_minutes);

    // Cosecha la celda y la deja vacia o lista para rebrotar (frutilla).
    void harvest();

    // Cierra el dia de la celda. Devuelve true si la planta sumo un dia de crecimiento.
    bool advance_day();

    bool is_ready() const;
    uint8_t growth_percent() const;
    Quality product_quality(uint8_t luck_roll) const;

private:
    std::optional<Crop> planted_crop;
    uint8_t waterings_today = 0;
};

#endif  // SOIL_TILE_H
