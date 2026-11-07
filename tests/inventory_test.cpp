#include <cstdint>

#include <gtest/gtest.h>

#include "game/player.h"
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

}  // namespace

TEST(PlayerInventoryTest, AddItemAcceptsQuantitiesAboveUint8Max) {
    Player player = make_player();

    EXPECT_EQ(player.add_item(ItemType::STRAWBERRY_SEED, 300), 0u);
    EXPECT_EQ(count_item(player, ItemType::STRAWBERRY_SEED), 300u);
    EXPECT_EQ(player.available_space_for(ItemType::STRAWBERRY_SEED), 150u);
}

TEST(PlayerInventoryTest, AddItemFillsAllSlotsAndReturnsLeftover) {
    Player player = make_player();

    EXPECT_EQ(player.add_item(ItemType::GOLD, 450), 0u);
    EXPECT_EQ(player.add_item(ItemType::GOLD, 1), 1u);
    EXPECT_EQ(count_item(player, ItemType::GOLD), 450u);
}

TEST(PlayerInventoryTest, MaxAddItemAccountsForTypeAndQuality) {
    Player player = make_player();
    EXPECT_EQ(player.add_item(ItemType::STRAWBERRY_SEED, 120), 0u);

    EXPECT_EQ(player.available_space_for(ItemType::STRAWBERRY_SEED, 0), 330u);
    EXPECT_EQ(player.available_space_for(ItemType::STRAWBERRY_SEED, 1), 300u);
}

TEST(PlayerInventoryTest, ToInventoryIncludesEquippedSlot) {
    Player player = make_player();

    player.select_slot(4);
    EXPECT_EQ(player.to_inventory().equipped_slot, 4u);

    // Un slot fuera de rango se ignora: no debe romper ni cambiar la seleccion.
    player.select_slot(INVENTORY_SIZE);
    EXPECT_EQ(player.to_inventory().equipped_slot, 4u);
}
