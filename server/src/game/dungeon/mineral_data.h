#ifndef MINERAL_DATA_H
#define MINERAL_DATA_H

#include <cstdint>
#include <string>

#include "../../../../common/protocol/protocol_enums.h"

// Propiedades inmutables de cada tipo de mineral según el enunciado.
struct MineralData {
    ItemType type = ItemType::NONE;
    std::string name;
    uint8_t hits_required = 1;
    uint32_t sell_price = 0;
    uint16_t min_room_level = 1;       // Oro sólo aparece desde sala 5
    uint8_t break_chance_percent = 0;  // Lapislázuli: 15% de romperse sin producto
    uint8_t orc_ambush_percent = 0;    // Plata: 10% de alertar manada de orcos
    // Peso relativo de aparicion entre los minerales de la sala: mas alto, mas comun.
    uint8_t spawn_weight = 1;
};

// Resultado devuelto al picar una roca.
struct MineResult {
    bool rock_destroyed = false;
    ItemType dropped_item = ItemType::NONE;
    uint32_t quantity = 0;
    bool triggered_orc_ambush = false;
};

#endif  // MINERAL_DATA_H
