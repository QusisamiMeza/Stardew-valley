#ifndef QUALITY_H
#define QUALITY_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "../../../../common/protocol/protocol_enums.h"

namespace quality {

const std::size_t LEVEL_COUNT = 5;
const uint8_t LUCK_SIDES = 100;
const uint8_t LUCK_CHANCE = 10;

// Indice en las tablas. Clampea porque el valor puede venir de la red o de un
// save viejo y no estar en el enum.
std::size_t index_of(Quality level);

const char* name_of(Quality level);

std::optional<Quality> from_name(const std::string& name);

// Precio unitario aplicando el multiplicador de calidad (x1, x1.25, x2, x4, x8).
uint32_t price_for(uint32_t base_price, Quality level);

// El nivel siguiente, topeado en el mejor.
Quality next_level(Quality level);

// La deuda de cuidado acumulada en el crecimiento de la planta.
// Es lo que define la calidad del producto final. Después
// entra lo de la suerte.
uint16_t debt_of(uint8_t late_waterings, uint8_t days_ready);

bool is_lucky(uint8_t luck_roll);

Quality from_debt(uint16_t debt, uint8_t luck_roll);

}  // namespace quality

#endif  // QUALITY_H
