#ifndef ECONOMY_CONFIG_H
#define ECONOMY_CONFIG_H

#include <unordered_map>

#include "../../../common/protocol/protocol_enums.h"

#include "config_types.h"

struct EconomyConfig {
    std::unordered_map<ItemType, ItemPrices> prices;
    std::unordered_map<AnimalType, ItemPrices> animal_prices;

    EconomyConfig() {
        // Semillas (compra en Pierre)
        prices[ItemType::STRAWBERRY_SEED] = ItemPrices{10, 0};
        prices[ItemType::GREEN_ONION_SEED] = ItemPrices{5, 0};
        prices[ItemType::POTATO_SEED] = ItemPrices{8, 0};
        prices[ItemType::PUMPKIN_SEED] = ItemPrices{20, 0};

        // Cultivos y productos animales (venta en Pierre)
        prices[ItemType::STRAWBERRY] = ItemPrices{0, 25};
        prices[ItemType::GREEN_ONION] = ItemPrices{0, 12};
        prices[ItemType::POTATO] = ItemPrices{0, 18};
        prices[ItemType::PUMPKIN] = ItemPrices{0, 50};
        prices[ItemType::MILK] = ItemPrices{0, 30};
        prices[ItemType::EGG] = ItemPrices{0, 3};

        // Minerales (venta en Clint)
        prices[ItemType::COAL] = ItemPrices{0, 10};
        prices[ItemType::LAPIS] = ItemPrices{0, 40};
        prices[ItemType::SILVER] = ItemPrices{0, 50};
        prices[ItemType::GOLD] = ItemPrices{0, 80};

        // Cofre y decoraciones (compra en Robin)
        prices[ItemType::CHEST] = ItemPrices{50, 0};
        prices[ItemType::FURNITURE_TABLE] = ItemPrices{60, 0};
        prices[ItemType::FURNITURE_CHAIR] = ItemPrices{35, 0};
        prices[ItemType::FURNITURE_LAMP] = ItemPrices{40, 0};
        prices[ItemType::FURNITURE_RUG] = ItemPrices{55, 0};
        prices[ItemType::FURNITURE_PLANT] = ItemPrices{30, 0};
        prices[ItemType::FURNITURE_PAINTING] = ItemPrices{70, 0};
        prices[ItemType::FURNITURE_VASE] = ItemPrices{40, 0};
        prices[ItemType::FURNITURE_BOX] = ItemPrices{25, 0};
        prices[ItemType::FURNITURE_SIGN] = ItemPrices{30, 0};
        prices[ItemType::FURNITURE_SMALL_BENCH] = ItemPrices{35, 0};
        prices[ItemType::FURNITURE_DECORATION] = ItemPrices{45, 0};
        prices[ItemType::FURNITURE_SHRUB] = ItemPrices{50, 0};
        prices[ItemType::FURNITURE_STATUE] = ItemPrices{90, 0};

        // Animales (compra y venta en Marnie)
        animal_prices[AnimalType::COW] = ItemPrices{80, 20};
        animal_prices[AnimalType::HEN] = ItemPrices{20, 5};
    }
};

#endif  // ECONOMY_CONFIG_H
