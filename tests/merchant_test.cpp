#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "config/economy_config.h"
#include "game/farm/farm.h"
#include "game/player.h"
#include "game/town/merchant/clint.h"
#include "game/town/merchant/marnie.h"
#include "game/town/merchant/pierre.h"
#include "game/town/merchant/robin.h"
#include "game/town/town.h"
#include "game/utils/position.h"

namespace {

Player make_player() { return Player(1, "ana", PlayerAppearance{}, 0, Position(0.0f, 0.0f)); }

uint32_t count_item(const Player& player, ItemType type) {
    uint32_t total = 0;
    for (const InventorySlot& slot: player.to_inventory().slots) {
        if (slot.type == type) {
            // cppcheck-suppress useStlAlgorithm
            total += slot.quantity;
        }
    }
    return total;
}

EconomyConfig economy_with_price(ItemType type, uint32_t buy_price) {
    EconomyConfig economy;
    economy.prices[type] = ItemPrices{.buy = buy_price, .sell = 0};
    return economy;
}

}  // namespace

TEST(PierreTest, BuyAddsItemsAndChargesGold) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 10));
    Player player = make_player();
    player.add_gold(100);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 5"), "Compraste 5 semillas por 50 de oro.");
    EXPECT_EQ(player.get_gold(), 50u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 5u);
}

TEST(PierreTest, BuyAcceptsQuantitiesAboveUint8Max) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 1));
    Player player = make_player();
    player.add_gold(300);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 300"), "Compraste 300 semillas por 300 de oro.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 300u);
}

TEST(PierreTest, BuyRejectsPurchaseThatDoesNotFitAtomically) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 10));
    Player player = make_player();
    player.add_gold(1000);
    EXPECT_EQ(player.add_item(ItemType::GOLD, 400), 0u);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 51"),
              "No tenes suficiente espacio en tu inventario.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 0u);
    EXPECT_EQ(count_item(player, ItemType::GOLD), 400u);
}

TEST(PierreTest, BuyRejectsCostOverflow) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, UINT32_MAX));
    Player player = make_player();
    player.add_gold(UINT32_MAX);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 2"), "No tenes suficiente oro.");
    EXPECT_EQ(player.get_gold(), UINT32_MAX);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 0u);
}

TEST(PierreTest, BuyRejectsMalformedQuantities) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 10));
    Player player = make_player();
    player.add_gold(1000);

    const std::string usage = "Uso: /comprar <nombre_semilla> <cantidad>";
    EXPECT_EQ(pierre.handle_buy(player, "frutilla 0"), usage);
    EXPECT_EQ(pierre.handle_buy(player, "frutilla -1"), usage);
    EXPECT_EQ(pierre.handle_buy(player, "frutilla 3abc"), usage);
    EXPECT_EQ(pierre.handle_buy(player, "frutilla 999999999999999999999"), usage);
    EXPECT_EQ(player.get_gold(), 1000u);
}

TEST(PierreTest, CatalogShowsAliasesAndBuyCommands) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 10));
    Player player = make_player();

    const std::string catalog = pierre.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("frutilla"), std::string::npos);
    EXPECT_NE(catalog.find("/comprar frutilla <cantidad>"), std::string::npos);
    EXPECT_NE(catalog.find("cebolla"), std::string::npos);
    EXPECT_NE(catalog.find("/comprar cebolla <cantidad>"), std::string::npos);
    EXPECT_EQ(catalog.find("Catalogo de semillas de Pierre"), std::string::npos);
}

TEST(PierreTest, BuyGreenOnionByAlias) {
    Pierre pierre(economy_with_price(ItemType::GREEN_ONION_SEED, 10));
    Player player = make_player();
    player.add_gold(100);

    EXPECT_EQ(pierre.handle_buy(player, "cebolla 3"), "Compraste 3 semillas por 30 de oro.");
    EXPECT_EQ(player.get_gold(), 70u);
    EXPECT_EQ(count_item(player, ItemType::GREEN_ONION_SEED), 3u);
}

TEST(PierreTest, SellCropPaysBasePriceTimesQuality) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::PUMPKIN, 3, static_cast<uint8_t>(Quality::EXCELLENT));

    // Calabaza: 50 de base, x2 por excelente.
    EXPECT_EQ(pierre.handle_sell(player, "calabaza 2 excelente"),
              "Le vendiste 2 Calabaza (excelente) a Pierre por 200 de oro.");
    EXPECT_EQ(player.get_gold(), 200u);
    EXPECT_EQ(count_item(player, ItemType::PUMPKIN), 1u);
}

TEST(PierreTest, SellCropWithoutQualitySellsBase) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::POTATO, 2);
    player.add_item(ItemType::POTATO, 2, static_cast<uint8_t>(Quality::PERFECT));

    EXPECT_EQ(pierre.handle_sell(player, "papa 2"),
              "Le vendiste 2 Papa (base) a Pierre por 36 de oro.");
    // Las perfectas no se tocan.
    EXPECT_EQ(player.count_item_exact(ItemType::POTATO, Quality::PERFECT), 2u);
    EXPECT_EQ(player.count_item_exact(ItemType::POTATO, Quality::BASE), 0u);
}

TEST(PierreTest, SellCropRequiresExactQualityStock) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 1);

    EXPECT_NE(pierre.handle_sell(player, "frutilla 1 excelente").find("No tenes suficientes"),
              std::string::npos);
    EXPECT_NE(pierre.handle_sell(player, "frutilla 1 dorada").find("Calidad invalida"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 1u);
}

TEST(PierreTest, SellAnimalProductsWithoutQuality) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::MILK, 2);
    player.add_item(ItemType::EGG, 5);

    EXPECT_EQ(pierre.handle_sell(player, "leche 2"), "Le vendiste 2 Leche a Pierre por 60 de oro.");
    EXPECT_EQ(pierre.handle_sell(player, "huevo"), "Le vendiste 1 Huevo a Pierre por 3 de oro.");
    EXPECT_EQ(player.get_gold(), 63u);
    EXPECT_EQ(count_item(player, ItemType::EGG), 4u);
}

TEST(PierreTest, SellMilkRejectsQuality) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::MILK, 3);

    EXPECT_NE(pierre.handle_sell(player, "leche 3 excelente").find("no tiene calidad"),
              std::string::npos);
    EXPECT_EQ(count_item(player, ItemType::MILK), 3u);
}

TEST(PierreTest, SellRejectsUnknownProductsAndBadQuantities) {
    Pierre pierre{EconomyConfig{}};
    Player player = make_player();
    player.add_item(ItemType::COAL, 1);
    player.add_item(ItemType::MILK, 1);

    EXPECT_EQ(pierre.handle_sell(player, "carbon 1"),
              "No compro ese producto. Escribi /consultar_catalogo para ver que compro.");
    EXPECT_NE(pierre.handle_sell(player, "leche 0").find("Uso"), std::string::npos);
    EXPECT_NE(pierre.handle_sell(player, "leche -1").find("Uso"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 0u);
}

TEST(PierreTest, SellUsesConfiguredPriceOverTheTable) {
    EconomyConfig economy;
    economy.prices[ItemType::EGG] = ItemPrices{.buy = 0, .sell = 7};
    Pierre pierre(economy);
    Player player = make_player();
    player.add_item(ItemType::EGG, 2);

    EXPECT_EQ(pierre.handle_command(player, "/vender", "huevo 2"),
              "Le vendiste 2 Huevo a Pierre por 14 de oro.");
}

TEST(MarnieTest, BuyAddsAnimalsAndChargesGold) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(100);

    EXPECT_EQ(marnie.handle_buy(player, "vaca"), "Compraste 1 vaca por 80 de oro.");
    EXPECT_EQ(player.get_gold(), 20u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 1u);
}

TEST(MarnieTest, BuyAcceptsPluralAliasAndMultipleAnimals) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(200);

    EXPECT_EQ(marnie.handle_buy(player, "vacas 2"), "Compraste 2 vacas por 160 de oro.");
    EXPECT_EQ(player.get_gold(), 40u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 2u);
}

TEST(MarnieTest, BuyRejectsMoreAnimalsThanTheFarmCanHold) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(1000);
    for (int i = 0; i < 5; ++i) {
        ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    }

    EXPECT_EQ(marnie.handle_buy(player, "vaca"),
              "No tenes espacio en la granja para esa cantidad de animales.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 5u);
}

TEST(MarnieTest, BuyRejectsWhenThereIsNotEnoughGold) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();

    EXPECT_EQ(marnie.handle_buy(player, "vaca"), "No tenes suficiente oro.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 0u);
}

TEST(MarnieTest, BuyRejectsMalformedRequests) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(1000);

    const std::string usage = "Uso: /comprar <nombre_animal> <cantidad>";
    EXPECT_EQ(marnie.handle_buy(player, ""), usage);
    EXPECT_EQ(marnie.handle_buy(player, "vaca 0"), usage);
    EXPECT_EQ(marnie.handle_buy(player, "vaca -1"), usage);
    EXPECT_EQ(marnie.handle_buy(player, "vaca 3abc"), usage);
    EXPECT_EQ(marnie.handle_buy(player, "vaca 999999999999999999999"), usage);
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(farm.get_animals().size(), 0u);
}

TEST(MarnieTest, BuyRejectsUnknownAnimal) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(1000);

    EXPECT_EQ(marnie.handle_buy(player, "cerdo"),
              "No trabajo con ese animal. Escribi /consultar_catalogo para ver mis animales.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(farm.get_animals().size(), 0u);
}

TEST(MarnieTest, SellRemovesAnimalsAndPaysResalePrice) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));

    EXPECT_EQ(marnie.handle_sell(player, "vacas 2"), "Vendiste 2 vacas por 40 de oro.");
    EXPECT_EQ(player.get_gold(), 40u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 0u);
}

TEST(MarnieTest, SellRejectsMoreAnimalsThanOwned) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));

    EXPECT_EQ(marnie.handle_sell(player, "gallinas 2"),
              "No tenes suficientes gallinas para vender.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(farm.animal_count(AnimalType::HEN), 1u);
}

TEST(MarnieTest, CatalogListsAvailableAnimals) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();

    const std::string catalog = marnie.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("- vaca: compra 80 oro, vende 20 oro (max 5)"), std::string::npos);
    EXPECT_NE(catalog.find("- gallina: compra 20 oro, vende 5 oro (max 10)"), std::string::npos);
}

TEST(MarnieTest, HandleCommandRoutesCatalogBuyAndSell) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(100);

    EXPECT_NE(marnie.handle_command(player, "/consultar_catalogo", "").find("- vaca"),
              std::string::npos);
    EXPECT_EQ(marnie.handle_command(player, "/comprar", "vaca"), "Compraste 1 vaca por 80 de oro.");
    EXPECT_EQ(marnie.handle_command(player, "/vender", "vaca"), "Vendiste 1 vaca por 20 de oro.");
    EXPECT_EQ(marnie.handle_command(player, "/regalar", ""),
              "No reconozco el comando '/regalar'. Escribi /consultar_catalogo para ver mis "
              "animales.");
}

TEST(PlayerInventoryTest, CountAndRemoveItemsAcrossSlots) {
    Player player = make_player();

    EXPECT_EQ(player.count_item(ItemType::COAL), 0u);

    // Agregamos 60 de carbón (deben repartirse en 2 slots: 50 y 10)
    EXPECT_EQ(player.add_item(ItemType::COAL, 60), 0u);
    EXPECT_EQ(player.count_item(ItemType::COAL), 60u);

    // Intentar remover más de lo que hay falla y no altera el inventario
    EXPECT_FALSE(player.remove_item(ItemType::COAL, 61));
    EXPECT_EQ(player.count_item(ItemType::COAL), 60u);

    // Remover 20 consume el slot parcial (10) y 10 del slot de 50
    EXPECT_TRUE(player.remove_item(ItemType::COAL, 20));
    EXPECT_EQ(player.count_item(ItemType::COAL), 40u);

    // Remover los 40 restantes vacía el inventario de ese item
    EXPECT_TRUE(player.remove_item(ItemType::COAL, 40));
    EXPECT_EQ(player.count_item(ItemType::COAL), 0u);
}

TEST(ClintTest, GreetingAndCatalog) {
    Clint clint;
    Player player = make_player();

    EXPECT_EQ(clint.get_name(), "clint");
    EXPECT_NE(clint.greeting().find("Clint"), std::string::npos);

    const std::string catalog = clint.handle_command(player, "/consultar_catalogo", "");
    EXPECT_NE(catalog.find("- Carbon: pago 10"), std::string::npos);
    EXPECT_NE(catalog.find("- Lapislazuli: pago 40"), std::string::npos);
    EXPECT_NE(catalog.find("- Plata: pago 50"), std::string::npos);
    EXPECT_NE(catalog.find("- Oro: pago 80"), std::string::npos);
}

TEST(ClintTest, SellMineralsAddsGoldAndRemovesItems) {
    Clint clint;
    Player player = make_player();
    EXPECT_EQ(player.add_item(ItemType::GOLD, 5), 0u);
    EXPECT_EQ(player.get_gold(), 0u);

    // Venta de 2 orbes de oro (80 cada uno = 160)
    const std::string response = clint.handle_command(player, "/vender", "orbe_oro 2");
    EXPECT_NE(response.find("Le vendiste 2 de Oro"), std::string::npos);
    EXPECT_NE(response.find("160 de oro"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 160u);
    EXPECT_EQ(player.count_item(ItemType::GOLD), 3u);
}

TEST(ClintTest, SellRejectsUnknownItemOrInsufficientQuantity) {
    Clint clint;
    Player player = make_player();
    EXPECT_EQ(player.add_item(ItemType::COAL, 2), 0u);

    // Item desconocido o no mineral
    EXPECT_EQ(clint.handle_command(player, "/vender", "manzana 1"),
              "No compro ese objeto. Solo compro minerales: carbon, lapis, plata y oro.");

    // Cantidad insuficiente
    EXPECT_EQ(clint.handle_command(player, "/vender", "carbon 5"),
              "No tenes suficientes unidades de ese mineral en tu inventario.");
    EXPECT_EQ(player.count_item(ItemType::COAL), 2u);
    EXPECT_EQ(player.get_gold(), 0u);
}

TEST(RobinTest, TownRegistersRobinAndRotatesCatalogDaily) {
    Farm farm;
    Town town(economy_with_price(ItemType::CHEST, 50), farm);

    Merchant* robin = town.find_merchant("robin");
    ASSERT_NE(robin, nullptr);
    EXPECT_EQ(robin->get_name(), "Robin");

    // Dia 1: cofre y primeros 6 accesorios estan disponibles; barril (indice 12) todavia no.
    Player player = make_player();
    player.add_gold(200);
    EXPECT_EQ(robin->handle_command(player, "/comprar", "cofre 1"),
              "Compraste 1 Cofre por 50 de oro.");
    EXPECT_EQ(count_item(player, ItemType::CHEST), 1u);
    EXPECT_EQ(robin->handle_command(player, "/comprar", "barril 1"),
              "No vendo ese producto hoy. Escribi /consultar_catalogo para ver mis productos.");

    // Dia 2: rota al siguiente bloque de 7 productos (barril disponible, cofre no).
    town.advance_day();
    EXPECT_EQ(robin->handle_command(player, "/comprar", "barril 1"),
              "Compraste 1 Barril pequeno por 35 de oro.");
    EXPECT_EQ(count_item(player, ItemType::SMALL_BARREL), 1u);
    EXPECT_EQ(robin->handle_command(player, "/comprar", "cofre 1"),
              "No vendo ese producto hoy. Escribi /consultar_catalogo para ver mis productos.");
}

TEST(RobinTest, MarketBonusDiscountsBuysAndDoublesSellsAcrossMerchants) {
    EconomyConfig economy;
    economy.prices[ItemType::STRAWBERRY_SEED] = ItemPrices{.buy = 20, .sell = 0};
    economy.prices[ItemType::STRAWBERRY] = ItemPrices{.buy = 0, .sell = 25};
    economy.prices[ItemType::CHEST] = ItemPrices{.buy = 50, .sell = 0};

    Farm farm;
    Town town(economy, farm);
    town.trigger_next_day_market_bonus();
    town.advance_day();

    Merchant* pierre = town.find_merchant("pierre");
    Merchant* clint = town.find_merchant("clint");
    Merchant* robin = town.find_merchant("robin");
    Merchant* marnie = town.find_merchant("marnie");
    ASSERT_NE(pierre, nullptr);
    ASSERT_NE(clint, nullptr);
    ASSERT_NE(robin, nullptr);
    ASSERT_NE(marnie, nullptr);

    Player player = make_player();
    player.add_gold(200);
    EXPECT_EQ(player.add_item(ItemType::STRAWBERRY, 1), 0u);
    EXPECT_EQ(player.add_item(ItemType::COAL, 1), 0u);

    // Pierre: semilla 20 -> 10 oro; venta frutilla base 25 -> 50 oro.
    EXPECT_EQ(pierre->handle_command(player, "/comprar", "frutilla 1"),
              "Compraste 1 semillas por 10 de oro.");
    EXPECT_EQ(pierre->handle_command(player, "/vender", "frutilla 1 base"),
              "Le vendiste 1 Frutilla (base) a Pierre por 50 de oro.");

    // Clint: carbon 10 -> 20 oro.
    EXPECT_NE(clint->handle_command(player, "/vender", "carbon 1").find("20 de oro"),
              std::string::npos);

    // Robin (dia 2: barril default 35 -> 17 oro).
    EXPECT_EQ(robin->handle_command(player, "/comprar", "barril 1"),
              "Compraste 1 Barril pequeno por 17 de oro.");

    // Marnie: vaca compra 80 -> 40 oro; reventa 20 -> 40 oro (sin ganancia al comprar y vender).
    const uint32_t gold_before_marnie = player.get_gold();
    EXPECT_EQ(marnie->handle_command(player, "/comprar", "vaca 1"),
              "Compraste 1 vaca por 40 de oro.");
    EXPECT_EQ(marnie->handle_command(player, "/vender", "vaca 1"),
              "Vendiste 1 vaca por 40 de oro.");
    EXPECT_EQ(player.get_gold(), gold_before_marnie);

    // Al dia siguiente se apaga el bono.
    town.advance_day();
    EXPECT_FALSE(pierre->has_market_bonus());
    EXPECT_FALSE(clint->has_market_bonus());
    EXPECT_FALSE(robin->has_market_bonus());
    EXPECT_FALSE(marnie->has_market_bonus());
}
