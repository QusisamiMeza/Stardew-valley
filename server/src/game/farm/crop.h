#ifndef CROP_H
#define CROP_H

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../game_clock.h"

// Fases de crecimiento que viajan en el growth_stage del snapshot: 0 recien
// plantada y GROWTH_STAGES - 1 lista para cosechar. El cliente elige el sprite
// con esto, asi que las dos puntas tienen que coincidir en el numero.
constexpr uint8_t GROWTH_STAGES = 5;
struct CropData {
    // Lo que crece en la celda de la Farm.
    CropType type;

    // Nombre en del cultivo, únicamente para hacer los prints xd,
    // importante borrarlo después.
    const char* name;

    // Lo que el jugador lleva en el inventario: la semilla que planta y el
    // producto que cosecha.
    ItemType seed;
    ItemType product;

    // Veces por dia que la planta pide agua.
    uint8_t waterings_per_day;
    // Dias necesarios para poder cosechar
    uint8_t days_to_harvest;

    // Dias hasta la cosecha siguiente sin volver a plantar (la frutilla).
    // Cero significa que la celda queda vacia al cosechar.
    uint8_t regrow_days;

    // La papa sigue creciendo aunque se le saltee un riego del dia.
    bool tolerates_skipped_watering;

    // Precio de venta antes del multiplicador de calidad.
    uint32_t base_price;

    // Si con esa cantidad de riegos la planta tomo suficiente agua en el dia.
    // El que decide si crece es el que llama: esto solo responde por el agua.
    constexpr bool was_watered_enough(uint8_t waterings_today) const {
        const uint8_t required = (tolerates_skipped_watering && waterings_per_day > 0) ?
                                         static_cast<uint8_t>(waterings_per_day - 1) :
                                         waterings_per_day;
        return waterings_today >= required;
    }

    constexpr bool is_ready(uint8_t days_growing) const { return days_growing >= days_to_harvest; }

    // Fase para el sprite. Una planta lista siempre esta en la ultima, asi el
    // cliente no tiene que saber cuantos dias tarda cada cultivo.
    constexpr uint8_t growth_stage(uint8_t days_growing) const {
        if (days_to_harvest == 0 || is_ready(days_growing)) {
            return GROWTH_STAGES - 1;
        }
        return static_cast<uint8_t>(days_growing * (GROWTH_STAGES - 1) / days_to_harvest);
    }

    // El dia se parte en tantas ventanas como riegos pida la planta: la
    // calabaza tiene una sola de 20 horas y la cebolla tres de algo mas de 6.
    // Devuelve en cual cae ese minuto del dia (0 a waterings_per_day - 1).
    constexpr uint8_t watering_window(uint16_t elapsed_minutes) const {
        if (waterings_per_day == 0) {
            return 0;
        }
        const uint32_t window =
                static_cast<uint32_t>(elapsed_minutes) * waterings_per_day / DAY_LENGTH_MINUTES;
        // Las 2:00 justas caen fuera: son el limite superior del dia.
        return window >= waterings_per_day ? static_cast<uint8_t>(waterings_per_day - 1) :
                                             static_cast<uint8_t>(window);
    }

    // Si la planta esta pidiendo agua en ese momento del dia: le falta el
    // riego de la ventana en la que esta. Regar de mas no adelanta nada, pero
    // regar temprano deja la ventana servida.
    constexpr bool needs_water_at(uint16_t elapsed_minutes, uint8_t waterings_today) const {
        if (waterings_today >= waterings_per_day) {
            return false;
        }
        return waterings_today <= watering_window(elapsed_minutes);
    }
};

constexpr std::size_t CROP_COUNT = 4;

// Los cuatro cultivos, para recorrerlos.
const std::array<CropData, CROP_COUNT>& all_crops();

// Los datos de un cultivo, o nullptr si no es uno de los cuatro (CropType::NONE
// incluido).
const CropData* crop_data(CropType type);

// El cultivo que planta esa semilla, o CropType::NONE si el item no es una
// semilla. Es lo que convierte la herramienta equipada en algo plantable.
CropType crop_from_seed(ItemType item);

// El nombre del cultivo para mostrar, o "nada" si no es uno de los cuatro.
// Nunca devuelve nullptr, asi el que imprime no tiene que chequear.
const char* crop_name(CropType type);

#endif  // CROP_H
