#ifndef QUALITY_H
#define QUALITY_H

#include <cstddef>
#include <cstdint>

#include "../../../../common/protocol/protocol_enums.h"

namespace quality {

const std::size_t LEVEL_COUNT = 5;
const uint8_t LUCK_SIDES = 100;
const uint8_t LUCK_CHANCE = 10;

// Indice en las tablas. Clampea porque el valor puede venir de la red o de un
// save viejo y no estar en el enum.
std::size_t index_of(Quality level);

const char* name_of(Quality level);

// El nivel siguiente, topeado en el mejor.
Quality next_level(Quality level);

// La deuda de cuidado acumulada en el crecimiento de la planta.
// Es lo que define la calidad del producto final. Después
// entra lo de la suerte.
uint16_t debt_of(uint8_t late_waterings, uint8_t days_ready);

bool is_lucky(uint8_t luck_roll);

Quality from_debt(uint16_t debt, uint8_t luck_roll);

// Multiplicador de precio para cultivos en porcentaje: 100 = x1, 125 = x1,25,
// 200 = x2, 400 = x4, 800 = x8.
uint32_t price_multiplier_percent(Quality level);

}  // namespace quality

#endif  // QUALITY_H
