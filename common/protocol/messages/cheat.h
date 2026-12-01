#ifndef CHEAT_H
#define CHEAT_H

#include <cstdint>

#include "../protocol_enums.h"

// Cheat disparado por el cliente (CommandType::CHEAT) y aplicado por el servidor.
// `value` tiene significado segun CheatType:
//   SET_HEALTH / SET_ENERGY           : cantidad de vida/energia
//   ADD_GOLD                          : delta de oro (puede ser negativo)
//   COMPLETE_BUNDLE                   : id de bundle (static_cast<uint8_t>(BundleType))
//   COMPLETE_ALL_BUNDLES              : sin parametro (0)
//   ADVANCE_DUNGEON_LEVEL             : niveles a subir (con signo)
//   WATER_ALL_CROPS / FEED_ALL_ANIMALS: sin parametro (0)
struct Cheat {
    CheatType type;
    int32_t value;
};

#endif  // CHEAT_H
