#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "config/economy_config.h"
#include "game/player.h"
#include "game/town/merchant/pierre.h"
#include "game/utils/position.h"

namespace {

Player make_player() {
    return Player(1, "ana", PlayerAppearance{}, 0, Position(0.0f, 0.0f));
}

uint32_t count_item(const Player& player, ItemType type) {
    uint32_t total = 0;
    for (const InventorySlot& slot: player.to_inventory().slots) {
        if (slot.type == type) {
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

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 5"),
              "Compraste 5 semillas por 50 de oro.");
    EXPECT_EQ(player.get_gold(), 50u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 5u);
}

TEST(PierreTest, BuyAcceptsQuantitiesAboveUint8Max) {
    Pierre pierre(economy_with_price(ItemType::STRAWBERRY_SEED, 1));
    Player player = make_player();
    player.add_gold(300);

    EXPECT_EQ(pierre.handle_buy(player, "frutilla 300"),
              "Compraste 300 semillas por 300 de oro.");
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
