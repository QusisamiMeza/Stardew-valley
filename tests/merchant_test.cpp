#include <cstdint>
#include <memory>
#include <string>

#include <gtest/gtest.h>

#include "config/economy_config.h"
#include "game/farm/farm.h"
#include "game/player.h"
#include "game/town/merchant/clint.h"
#include "game/town/merchant/marnie.h"
#include "game/town/merchant/pierre.h"
#include "game/town/merchant/robin.h"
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

EconomyConfig empty_economy() { return EconomyConfig{}; }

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
    EXPECT_NE(catalog.find("verdeo"), std::string::npos);
    EXPECT_NE(catalog.find("/comprar verdeo <cantidad>"), std::string::npos);
    EXPECT_EQ(catalog.find("Catalogo de semillas de Pierre"), std::string::npos);
}

TEST(PierreTest, BuyGreenOnionByAlias) {
    Pierre pierre(economy_with_price(ItemType::GREEN_ONION_SEED, 10));
    Player player = make_player();
    player.add_gold(100);

    EXPECT_EQ(pierre.handle_buy(player, "verdeo 3"), "Compraste 3 semillas por 30 de oro.");
    EXPECT_EQ(player.get_gold(), 70u);
    EXPECT_EQ(count_item(player, ItemType::GREEN_ONION_SEED), 3u);
}

TEST(PierreTest, BuyUsesBasePriceWhenConfigIsEmpty) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_gold(100);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 5"), "Compraste 5 semillas por 50 de oro.");
    EXPECT_EQ(player.get_gold(), 50u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 5u);

    EXPECT_EQ(pierre.handle_buy(player, "verdeo 2"), "Compraste 2 semillas por 10 de oro.");
    EXPECT_EQ(player.get_gold(), 40u);
    EXPECT_EQ(count_item(player, ItemType::GREEN_ONION_SEED), 2u);

    EXPECT_EQ(pierre.handle_buy(player, "papa 1"), "Compraste 1 semillas por 8 de oro.");
    EXPECT_EQ(player.get_gold(), 32u);
    EXPECT_EQ(count_item(player, ItemType::POTATO_SEED), 1u);

    EXPECT_EQ(pierre.handle_buy(player, "calabaza 1"), "Compraste 1 semillas por 20 de oro.");
    EXPECT_EQ(player.get_gold(), 12u);
    EXPECT_EQ(count_item(player, ItemType::PUMPKIN_SEED), 1u);
}

TEST(PierreTest, GreetingMentionsSell) {
    Pierre pierre(empty_economy());
    EXPECT_NE(pierre.greeting().find("/vender"), std::string::npos);
}

TEST(PierreTest, SellCropAddsGoldAndRemovesItem) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 3, static_cast<uint8_t>(Quality::BASE));

    const std::string result = pierre.handle_sell(player, "frutilla 2");
    EXPECT_NE(result.find("Vendiste 2 frutilla por 50 de oro."), std::string::npos);
    EXPECT_EQ(player.get_gold(), 50u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 1u);
}

TEST(PierreTest, SellCropUsesQualityMultiplier) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::AMAZING));

    const std::string result = pierre.handle_sell(player, "frutilla 2");
    EXPECT_NE(result.find("Vendiste 2 frutilla por 200 de oro."), std::string::npos);
    EXPECT_EQ(player.get_gold(), 200u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 0u);
}

TEST(PierreTest, SellMilkAndEggUseFixedPrices) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::MILK, 2);
    player.add_item(ItemType::EGG, 5);

    EXPECT_NE(pierre.handle_sell(player, "leche 2").find("60 de oro"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 60u);
    EXPECT_EQ(count_item(player, ItemType::MILK), 0u);

    EXPECT_NE(pierre.handle_sell(player, "huevo 5").find("15 de oro"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 75u);
    EXPECT_EQ(count_item(player, ItemType::EGG), 0u);
}

TEST(PierreTest, SellRejectsNonFarmProducts) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::COAL, 10);

    const std::string result = pierre.handle_sell(player, "carbon 2");
    EXPECT_EQ(result, "No compro ese producto.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::COAL), 10u);
}

TEST(PierreTest, SellRejectsMalformedQuantity) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 5);

    const std::string usage = "Uso: /vender <producto> <cantidad>";
    EXPECT_EQ(pierre.handle_sell(player, "frutilla 0"), usage);
    EXPECT_EQ(pierre.handle_sell(player, "frutilla -1"), usage);
    EXPECT_EQ(pierre.handle_sell(player, "frutilla 3abc"), usage);
    EXPECT_EQ(pierre.handle_sell(player, "frutilla 999999999999999999999"), usage);
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 5u);
}

TEST(PierreTest, SellRejectsWhenPlayerDoesNotHaveEnough) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 2);

    const std::string result = pierre.handle_sell(player, "frutilla 5");
    EXPECT_EQ(result, "No tenes suficiente cantidad de ese producto para vender.");
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 2u);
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
              "No tenes suficientes gallinas para vender.");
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
    Clint clint{EconomyConfig{}};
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
    Clint clint{EconomyConfig{}};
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
    Clint clint{EconomyConfig{}};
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

// =============================================================================
// RobinTest
// =============================================================================

// --- Catalogo ---

TEST(RobinTest, CatalogShowsExactlySevenProducts) {
    Robin robin(empty_economy());
    Player player = make_player();

    const std::string catalog = robin.handle_command(player, "/consultar_catalogo", "");

    // Contamos lineas con " -> /comprar" como proxy de cada entrada del catalogo.
    std::size_t count = 0;
    std::size_t pos = 0;
    while ((pos = catalog.find("-> /comprar", pos)) != std::string::npos) {
        ++count;
        ++pos;
    }
    EXPECT_EQ(count, 7u);
}

TEST(RobinTest, CatalogPageAContainsCofre) {
    Robin robin(empty_economy());
    Player player = make_player();

    const std::string catalog = robin.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("cofre"), std::string::npos);
    EXPECT_NE(catalog.find("/comprar cofre <cantidad>"), std::string::npos);
}

TEST(RobinTest, CatalogChangeAfterAdvanceDay) {
    Robin robin(empty_economy());
    Player player = make_player();

    const std::string page_a = robin.handle_command(player, "/consultar_catalogo", "");
    robin.advance_day();
    const std::string page_b = robin.handle_command(player, "/consultar_catalogo", "");

    // La pagina A tiene "cofre"; la pagina B no.
    EXPECT_NE(page_a.find("cofre"), std::string::npos);
    EXPECT_EQ(page_b.find("cofre"), std::string::npos);

    // La pagina B tiene "florero"; la pagina A no.
    EXPECT_EQ(page_a.find("florero"), std::string::npos);
    EXPECT_NE(page_b.find("florero"), std::string::npos);
}

TEST(RobinTest, CatalogRotatesBackAfterTwoDays) {
    Robin robin(empty_economy());
    Player player = make_player();

    const std::string page_a_first = robin.handle_command(player, "/consultar_catalogo", "");
    robin.advance_day();
    robin.advance_day();
    const std::string page_a_second = robin.handle_command(player, "/consultar_catalogo", "");

    EXPECT_EQ(page_a_first, page_a_second);
}

// --- Compra ---

TEST(RobinTest, BuyChestAddsItemAndChargesGold) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(100);

    const std::string result = robin.handle_command(player, "/comprar", "cofre 1");

    EXPECT_NE(result.find("Compraste 1"), std::string::npos);
    EXPECT_NE(result.find("de oro"), std::string::npos);
    EXPECT_EQ(count_item(player, ItemType::CHEST), 1u);
    EXPECT_LT(player.get_gold(), 100u);
}

TEST(RobinTest, BuyFurnitureAddsCorrectItemType) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(200);

    robin.handle_command(player, "/comprar", "mesa 1");
    EXPECT_EQ(count_item(player, ItemType::FURNITURE_TABLE), 1u);
}

TEST(RobinTest, BuyUsesBasePriceWhenConfigIsEmpty) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(50);  // precio base del cofre es exactamente 50

    robin.handle_command(player, "/comprar", "cofre 1");

    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::CHEST), 1u);
}

TEST(RobinTest, BuyUsesConfigPriceWhenPresent) {
    EconomyConfig economy;
    economy.prices[ItemType::CHEST] = ItemPrices{.buy = 10, .sell = 0};
    Robin robin(economy);
    Player player = make_player();
    player.add_gold(100);

    robin.handle_command(player, "/comprar", "cofre 1");

    EXPECT_EQ(player.get_gold(), 90u);  // 100 - 10 (config), no 50 (base)
}

TEST(RobinTest, BuyRejectsProductFromOtherPage) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(500);

    // Pagina A activa: "florero" es de pagina B, no debe encontrarse.
    const std::string result = robin.handle_command(player, "/comprar", "florero 1");

    EXPECT_NE(result.find("no esta en mi catalogo de hoy"), std::string::npos);
    EXPECT_EQ(count_item(player, ItemType::FURNITURE_VASE), 0u);
    EXPECT_EQ(player.get_gold(), 500u);
}

TEST(RobinTest, BuyRejectsWhenNotEnoughGold) {
    Robin robin(empty_economy());
    Player player = make_player();
    // Sin gold: precio base del cofre es 50, no alcanza.

    const std::string result = robin.handle_command(player, "/comprar", "cofre 1");

    EXPECT_NE(result.find("No tenes suficiente oro"), std::string::npos);
    EXPECT_EQ(count_item(player, ItemType::CHEST), 0u);
}

TEST(RobinTest, BuyRejectsWhenNoInventorySpace) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(10000);
    // Llenamos el inventario con gold (400 unidades, ocupa todos los slots libres).
    player.add_item(ItemType::GOLD, 400);

    const std::string result = robin.handle_command(player, "/comprar", "cofre 51");

    EXPECT_NE(result.find("No tenes suficiente espacio"), std::string::npos);
    EXPECT_EQ(count_item(player, ItemType::CHEST), 0u);
}

TEST(RobinTest, BuyRejectsMalformedQuantity) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(1000);

    const std::string usage = "Uso: /comprar <producto> <cantidad>";
    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre 0"), usage);
    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre -1"), usage);
    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre 3abc"), usage);
    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre 999999999999999999999"), usage);
    EXPECT_EQ(player.get_gold(), 1000u);
}

TEST(RobinTest, BuyRejectsEmptyAlias) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(1000);

    EXPECT_EQ(robin.handle_command(player, "/comprar", ""), "Uso: /comprar <producto> <cantidad>");
    EXPECT_EQ(player.get_gold(), 1000u);
}

// --- Greeting y routing ---

TEST(RobinTest, GreetingMentionsCommandsAndName) {
    Robin robin(empty_economy());

    EXPECT_NE(robin.greeting().find("Robin"), std::string::npos);
    EXPECT_NE(robin.greeting().find("/consultar_catalogo"), std::string::npos);
    EXPECT_NE(robin.greeting().find("/comprar"), std::string::npos);
}

TEST(RobinTest, HandleCommandRoutesToCatalogAndBuy) {
    Robin robin(empty_economy());
    Player player = make_player();
    player.add_gold(500);

    EXPECT_NE(robin.handle_command(player, "/consultar_catalogo", "").find("cofre"),
              std::string::npos);
    EXPECT_NE(robin.handle_command(player, "/comprar", "cofre 1").find("Compraste"),
              std::string::npos);
    EXPECT_NE(robin.handle_command(player, "/regalar", "").find("No reconozco"), std::string::npos);
}

TEST(RobinTest, GetNameReturnsRobin) {
    Robin robin(empty_economy());
    EXPECT_EQ(robin.get_name(), "Robin");
}

TEST(MerchantMarketBonusTest, PierreSeedBuyDiscountAndCropSellDouble) {
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 20), pricing);
    Player player = make_player();
    player.add_gold(100);
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::AMAZING));

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 1"), "Compraste 1 semillas por 20 de oro.");
    EXPECT_EQ(player.get_gold(), 80u);

    pricing->set_active(true);
    EXPECT_EQ(pierre.handle_buy(player, "frutilla 1"), "Compraste 1 semillas por 10 de oro.");
    EXPECT_EQ(player.get_gold(), 70u);

    EXPECT_NE(pierre.handle_sell(player, "frutilla 1").find("200 de oro"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 270u);
}

TEST(MerchantMarketBonusTest, RobinBuyDiscount) {
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    Robin robin(empty_economy(), pricing);
    Player player = make_player();
    player.add_gold(200);

    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre 1"),
              "Compraste 1 cofre por 50 de oro.");
    EXPECT_EQ(player.get_gold(), 150u);

    pricing->set_active(true);
    EXPECT_EQ(robin.handle_command(player, "/comprar", "cofre 1"),
              "Compraste 1 cofre por 25 de oro.");
    EXPECT_EQ(player.get_gold(), 125u);
}

TEST(MerchantMarketBonusTest, ClintSellDouble) {
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    Clint clint(EconomyConfig{}, pricing);
    Player player = make_player();
    player.add_item(ItemType::COAL, 4);

    EXPECT_NE(clint.handle_command(player, "/vender", "carbon 1").find("10 de oro"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 10u);

    pricing->set_active(true);
    EXPECT_NE(clint.handle_command(player, "/vender", "carbon 1").find("20 de oro"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 30u);
}

TEST(PierreQualitySellTest, SellsOnlyTheRequestedQuality) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::BASE));
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::PERFECT));

    const std::string result = pierre.handle_sell(player, "frutilla 2 perfecta");

    EXPECT_NE(result.find("Vendiste 2 frutilla por 400 de oro."), std::string::npos)
            << "Actual: " << result;
    EXPECT_EQ(player.get_gold(), 400u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 2u);
}

TEST(PierreQualitySellTest, RejectsWhenTheRequestedQualityIsNotEnough) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::PERFECT));

    const std::string result = pierre.handle_sell(player, "frutilla 3 perfecta");

    EXPECT_NE(result.find("con calidad perfecta"), std::string::npos) << "Actual: " << result;
    EXPECT_EQ(player.get_gold(), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 2u);
}

TEST(PierreQualitySellTest, WithoutQualitySellsWorstFirst) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 2, static_cast<uint8_t>(Quality::BASE));
    player.add_item(ItemType::STRAWBERRY, 1, static_cast<uint8_t>(Quality::PERFECT));

    const std::string result = pierre.handle_sell(player, "frutilla 3");

    EXPECT_NE(result.find("Vendiste 3 frutilla (2 base, 1 perfecta) por 250 de oro."),
              std::string::npos)
            << "Actual: " << result;
    EXPECT_EQ(player.get_gold(), 250u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 0u);
}

TEST(PierreQualitySellTest, RejectsAnUnknownQuality) {
    Pierre pierre(empty_economy());
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 1);

    EXPECT_EQ(pierre.handle_sell(player, "frutilla 1 dorada"),
              "Calidad invalida. Opciones: base, buena, excelente, increible, perfecta.");
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY), 1u);
}

TEST(PierreCatalogTest, ShowsDefaultSeedPricesWhenConfigIsEmpty) {
    Pierre pierre(empty_economy());
    Player player = make_player();

    const std::string catalog = pierre.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("- frutilla (Semilla de Frutilla): 10 oro"), std::string::npos);
    EXPECT_NE(catalog.find("- verdeo (Semilla de Cebolla de verdeo): 5 oro"), std::string::npos);
    EXPECT_NE(catalog.find("- papa (Semilla de Papa): 8 oro"), std::string::npos);
    EXPECT_NE(catalog.find("- calabaza (Semilla de Calabaza): 20 oro"), std::string::npos);
}

TEST(PierreCatalogTest, ShowsWhatPierreBuysAndAllQualityPrices) {
    Pierre pierre(empty_economy());
    Player player = make_player();

    const std::string catalog = pierre.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("Compra de productos:"), std::string::npos);
    EXPECT_NE(catalog.find("- frutilla (Frutilla): base 25, buena 31, excelente 50, increible 100, "
                           "perfecta 200 oro"),
              std::string::npos)
            << "Actual: " << catalog;
    EXPECT_NE(catalog.find("- leche (Leche): 30 oro"), std::string::npos);
}

TEST(PierreCatalogTest, AppliesTheMarketBonusToBuyingPrices) {
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    pricing->set_active(true);
    Pierre pierre(empty_economy(), pricing);
    Player player = make_player();

    const std::string catalog = pierre.handle_command(player, "/consultar_catalogo", "");

    EXPECT_NE(catalog.find("base 50, buena 62, excelente 100, increible 200, perfecta 400 oro"),
              std::string::npos)
            << "Actual: " << catalog;
    EXPECT_NE(catalog.find("- leche (Leche): 60 oro"), std::string::npos);
}

TEST(MarnieCatalogTest, ShowsWhatMarnieBuys) {
    Farm farm;
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    Marnie marnie(farm, pricing);
    Player player = make_player();

    const std::string catalog = marnie.handle_command(player, "/consultar_catalogo", "");
    EXPECT_NE(catalog.find("Compra de animales (lo que pago):"), std::string::npos);
    EXPECT_NE(catalog.find("- vaca: 80 oro"), std::string::npos) << "Actual: " << catalog;

    pricing->set_active(true);
    const std::string bonus_catalog = marnie.handle_command(player, "/consultar_catalogo", "");
    EXPECT_NE(bonus_catalog.find("- vaca: 160 oro"), std::string::npos)
            << "Actual: " << bonus_catalog;
}

TEST(MerchantMarketBonusTest, MarnieBuyDiscountAndSellDouble) {
    std::shared_ptr<MarketPricing> pricing = std::make_shared<MarketPricing>();
    Farm farm;
    Marnie marnie(farm, pricing);
    Player player = make_player();
    player.add_gold(200);

    EXPECT_EQ(marnie.handle_buy(player, "gallina 1"), "Compraste 1 gallina por 20 de oro.");
    EXPECT_EQ(player.get_gold(), 180u);

    pricing->set_active(true);
    EXPECT_EQ(marnie.handle_buy(player, "gallina 1"), "Compraste 1 gallina por 10 de oro.");
    EXPECT_EQ(player.get_gold(), 170u);

    EXPECT_NE(marnie.handle_sell(player, "gallina 1").find("40 de oro"), std::string::npos);
    EXPECT_EQ(player.get_gold(), 210u);
}
