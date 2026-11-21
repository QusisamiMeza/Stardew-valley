#ifndef ECONOMY_CONFIG_H
#define ECONOMY_CONFIG_H

#include <unordered_map>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct EconomyConfig {
    std::unordered_map<ItemType, ItemPrices> prices;

    EconomyConfig() {
        // Semillas (compra en Pierre)
        prices[ItemType::STRAWBERRY_SEED] = {.buy = 15, .sell = 0};
        prices[ItemType::GREEN_ONION_SEED] = {.buy = 5, .sell = 0};
        prices[ItemType::POTATO_SEED] = {.buy = 10, .sell = 0};
        prices[ItemType::PUMPKIN_SEED] = {.buy = 25, .sell = 0};
        // Cultivos (precio base de venta en Pierre, del enunciado)
        prices[ItemType::STRAWBERRY] = {.buy = 0, .sell = 25};
        prices[ItemType::GREEN_ONION] = {.buy = 0, .sell = 12};
        prices[ItemType::POTATO] = {.buy = 0, .sell = 18};
        prices[ItemType::PUMPKIN] = {.buy = 0, .sell = 50};
        // Productos animales (venta en Pierre, del enunciado)
        prices[ItemType::MILK] = {.buy = 0, .sell = 30};
        prices[ItemType::EGG] = {.buy = 0, .sell = 3};
        // Carpinteria (compra en Robin)
        prices[ItemType::CHEST] = {.buy = 50, .sell = 0};
    }

    ItemPrices for_item(ItemType type) const {
        const auto it = prices.find(type);
        return it != prices.end() ? it->second : ItemPrices{};
    }
};

#endif  // ECONOMY_CONFIG_H
