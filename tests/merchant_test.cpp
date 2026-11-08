#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "config/economy_config.h"
#include "game/farm/farm.h"
#include "game/player.h"
#include "game/town/merchant/marnie.h"
#include "game/town/merchant/pierre.h"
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
              "No tenés suficiente espacio en tu inventario.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 0u);
    EXPECT_EQ(count_item(player, ItemType::GOLD), 400u);
}

TEST(PierreTest, BuyRejectsCostOverflow) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, UINT32_MAX));
    Player player = make_player();
    player.add_gold(UINT32_MAX);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 2"), "No tenés suficiente oro.");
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
              "No tenés espacio en la granja para esa cantidad de animales.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 5u);
}

TEST(MarnieTest, BuyRejectsWhenThereIsNotEnoughGold) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();

    EXPECT_EQ(marnie.handle_buy(player, "vaca"), "No tenés suficiente oro.");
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
              "No trabajo con ese animal. Escribí /consultar_catalogo para ver mis animales.");
    EXPECT_EQ(player.get_gold(), 1000u);
    EXPECT_EQ(farm.get_animals().size(), 0u);
}

TEST(MarnieTest, SellRemovesAnimalsAndPaysThePurchasePrice) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));

    EXPECT_EQ(marnie.handle_sell(player, "vacas 2"), "Vendiste 2 vacas por 160 de oro.");
    EXPECT_EQ(player.get_gold(), 160u);
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 0u);
}

TEST(MarnieTest, SellRejectsMoreAnimalsThanOwned) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));

    EXPECT_EQ(marnie.handle_sell(player, "gallinas 2"),
              "No tenés suficientes gallinas para vender.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(farm.animal_count(AnimalType::HEN), 1u);
}

TEST(MarnieTest, CatalogListsAvailableAnimals) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();

    const std::string catalog = marnie.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("- vaca: 80 oro (max 5)"), std::string::npos);
    EXPECT_NE(catalog.find("- gallina: 20 oro (max 10)"), std::string::npos);
}

TEST(MarnieTest, HandleCommandRoutesCatalogBuyAndSell) {
    Farm farm;
    Marnie marnie(farm);
    Player player = make_player();
    player.add_gold(100);

    EXPECT_NE(marnie.handle_command(player, "/consultar_catalogo", "").find("- vaca"),
              std::string::npos);
    EXPECT_EQ(marnie.handle_command(player, "/comprar", "vaca"), "Compraste 1 vaca por 80 de oro.");
    EXPECT_EQ(marnie.handle_command(player, "/vender", "vaca"), "Vendiste 1 vaca por 80 de oro.");
    EXPECT_EQ(marnie.handle_command(player, "/regalar", ""),
              "No reconozco el comando '/regalar'. Escribi /consultar_catalogo para ver mis "
              "animales.");
}
