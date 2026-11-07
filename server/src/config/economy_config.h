#ifndef ECONOMY_CONFIG_H
#define ECONOMY_CONFIG_H

#include <unordered_map>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct EconomyConfig {
    std::unordered_map<ItemType, ItemPrices> prices;
};

#endif  // ECONOMY_CONFIG_H
