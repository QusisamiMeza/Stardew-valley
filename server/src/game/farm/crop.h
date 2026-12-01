#ifndef CROP_H
#define CROP_H

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"
#include "../game_clock.h"

struct CropData {
    // Lo que crece en la celda de la Farm.
    CropType type;
    const char* name;

    // Lo que el jugador lleva en el inventario: la semilla que planta y el
    // producto que cosecha.
    ItemType seed;
    ItemType product;
    uint8_t waterings_per_day;
    uint8_t days_to_harvest;

    // Dias hasta la cosecha siguiente sin volver a plantar (la frutilla).
    // Cero significa que la celda queda vacia al cosechar.
    uint8_t regrow_days;

    // La papa sigue creciendo aunque se le saltee un riego del dia.
    bool tolerates_skipped_watering;

    // Precio de venta antes del multiplicador de calidad.
    uint32_t base_price;

    constexpr bool was_watered_enough(uint8_t waterings_today) const {
        const uint8_t required = (tolerates_skipped_watering && waterings_per_day > 0) ?
                                         static_cast<uint8_t>(waterings_per_day - 1) :
                                         waterings_per_day;
        return waterings_today >= required;
    }

    constexpr bool is_ready(uint8_t days_growing) const { return days_growing >= days_to_harvest; }

    // Con este dato el cliente puede dibujar la fase de crecimiento del cultivo.
    // Tengo entendido que un cultivo específico tiene distintas cantidades de sprites.
    constexpr uint8_t growth_percent(uint8_t days_growing) const {
        if (days_to_harvest == 0 || is_ready(days_growing)) {
            return 100;
        }
        return static_cast<uint8_t>(days_growing * 100 / days_to_harvest);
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

    // Si el riego numero n, dado en ese momento, llego tarde. Cada riego tiene
    // media ventana de margen desde que la planta lo pide: cuando abre su
    // ventana o, el dia que se planto, desde planted_at si la ventana ya estaba
    // abierta. Los demas dias planted_at vale 0.
    bool is_watering_late(uint16_t elapsed_minutes, uint8_t watering_index,
                          uint16_t planted_at) const {
        if (waterings_per_day == 0) {
            return false;
        }
        const uint16_t window_length = DAY_LENGTH_MINUTES / waterings_per_day;
        const uint16_t opens = static_cast<uint16_t>(watering_index * window_length);
        const uint16_t asked_at = opens > planted_at ? opens : planted_at;
        return elapsed_minutes >= asked_at + window_length / 2;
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

    // Los riegos que no llegaron y ya estaban vencidos al cerrar el dia.
    uint8_t missing_waterings(uint8_t waterings_today) const;
    static uint8_t add_saturating(uint8_t current, uint8_t amount);
};

#endif  // CROP_H
