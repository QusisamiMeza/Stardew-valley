#include "game/player.h"

#include <algorithm>
#include <array>
#include <numeric>
#include <vector>

#include <gtest/gtest.h>

namespace {

Player make_player() { return Player(1, "ana", PlayerAppearance{}, 1, Position(5.0f, 5.0f)); }

// Cuenta cuantos slots del inventario tienen ese tipo y esa calidad.
int slots_with(const Player& player, ItemType type, uint8_t quality) {
    const std::vector<InventorySlot> slots = player.to_inventory().slots;
    return static_cast<int>(
            std::count_if(slots.begin(), slots.end(), [type, quality](const InventorySlot& slot) {
                return slot.type == type && slot.quality == quality;
            }));
}

// La cantidad total de ese tipo y calidad, sumando todas las pilas.
int total_of(const Player& player, ItemType type, uint8_t quality) {
    const std::vector<InventorySlot> slots = player.to_inventory().slots;
    return std::accumulate(
            slots.begin(), slots.end(), 0, [type, quality](int acc, const InventorySlot& slot) {
                return (slot.type == type && slot.quality == quality) ? acc + slot.quantity : acc;
            });
}

}  // namespace

// Un jugador recien creado tiene el inventario vacio: las herramientas se las
// da el World al entrar a la partida.
TEST(PlayerInventoryTest, StartsEmpty) {
    Player player = make_player();

    const Inventory inventory = player.to_inventory();
    ASSERT_EQ(inventory.slots.size(), INVENTORY_SIZE);
    for (const InventorySlot& slot: inventory.slots) {
        EXPECT_EQ(slot.type, ItemType::NONE);
        EXPECT_EQ(slot.quantity, 0u);
    }
}

// Dos agregados del mismo tipo y calidad caen en la misma pila.
TEST(PlayerInventoryTest, SameTypeAndQualityStacksInOneSlot) {
    Player player = make_player();

    EXPECT_EQ(player.add_item(ItemType::COAL, 3), 0u);
    EXPECT_EQ(player.add_item(ItemType::COAL, 2), 0u);

    EXPECT_EQ(slots_with(player, ItemType::COAL, 0), 1);
    EXPECT_EQ(total_of(player, ItemType::COAL, 0), 5);
}

// Mismo tipo pero otra calidad es otra pila: lo pide el enunciado.
TEST(PlayerInventoryTest, DifferentQualityDoesNotStack) {
    Player player = make_player();

    player.add_item(ItemType::STRAWBERRY, 4, 0);
    player.add_item(ItemType::STRAWBERRY, 6, 2);

    EXPECT_EQ(slots_with(player, ItemType::STRAWBERRY, 0), 1);
    EXPECT_EQ(slots_with(player, ItemType::STRAWBERRY, 2), 1);
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, 0), 4);
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, 2), 6);
}

// Una pila llega hasta MAX_UNITS y el resto abre otro slot.
TEST(PlayerInventoryTest, AStackOverflowsIntoTheNextSlot) {
    Player player = make_player();

    EXPECT_EQ(player.add_item(ItemType::COAL, MAX_UNITS + 10), 0u);

    EXPECT_EQ(slots_with(player, ItemType::COAL, 0), 2);
    EXPECT_EQ(total_of(player, ItemType::COAL, 0), MAX_UNITS + 10);
}

// Primero se completan las pilas empezadas y despues se abren slots nuevos: si
// fuese al revés el inventario se fragmentaria y se llenaria antes de tiempo.
TEST(PlayerInventoryTest, PartialStacksAreFilledBeforeEmptySlots) {
    Player player = make_player();
    player.add_item(ItemType::COAL, 40);
    player.add_item(ItemType::EGG, 1);

    player.add_item(ItemType::COAL, 5);

    EXPECT_EQ(slots_with(player, ItemType::COAL, 0), 1);
    EXPECT_EQ(total_of(player, ItemType::COAL, 0), 45);
}

// Lo que no entra vuelve como sobrante, y lo que si entro se queda.
TEST(PlayerInventoryTest, WhatDoesNotFitComesBackAsLeftover) {
    Player player = make_player();

    // Nueve tipos distintos llenan los nueve slots.
    const std::array<ItemType, INVENTORY_SIZE> fillers = {
            ItemType::PICKAXE, ItemType::WATERING_CAN, ItemType::HOE,
            ItemType::SWORD,   ItemType::COAL,         ItemType::LAPIS,
            ItemType::SILVER,  ItemType::GOLD,         ItemType::MILK};
    for (ItemType filler: fillers) {
        ASSERT_EQ(player.add_item(filler, 1), 0u);
    }

    // Un decimo tipo no tiene donde entrar.
    EXPECT_EQ(player.add_item(ItemType::EGG, 7), 7u);
    EXPECT_EQ(slots_with(player, ItemType::EGG, 0), 0);

    // Pero uno de los que ya estan sigue apilando: entran 49 y sobran 11.
    EXPECT_EQ(player.add_item(ItemType::COAL, 60), 11u);
    EXPECT_EQ(total_of(player, ItemType::COAL, 0), MAX_UNITS);
}

// Agregar nada no es un error ni ocupa un slot.
TEST(PlayerInventoryTest, AddingNothingIsANoOp) {
    Player player = make_player();

    EXPECT_EQ(player.add_item(ItemType::COAL, 0), 0u);
    EXPECT_EQ(player.add_item(ItemType::NONE, 5), 0u);

    EXPECT_EQ(slots_with(player, ItemType::COAL, 0), 0);
    EXPECT_EQ(slots_with(player, ItemType::NONE, 0), static_cast<int>(INVENTORY_SIZE));
}

// consume_equipped resta de a uno y libera el slot con la ultima unidad.
TEST(PlayerInventoryTest, ConsumeEquippedSpendsOneAndFreesTheSlot) {
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY_SEED, 2);
    player.select_slot(0);
    ASSERT_EQ(player.get_current_tool(), ItemType::STRAWBERRY_SEED);

    EXPECT_TRUE(player.consume_equipped());
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY_SEED, 0), 1);

    // La ultima unidad vacia el slot.
    EXPECT_TRUE(player.consume_equipped());
    EXPECT_EQ(player.get_current_tool(), ItemType::NONE);
    EXPECT_EQ(slots_with(player, ItemType::STRAWBERRY_SEED, 0), 0);

    // Y sobre un slot vacio no hay nada que gastar.
    EXPECT_FALSE(player.consume_equipped());
}

// Consumir respeta la calidad del slot equipado, no mezcla pilas.
TEST(PlayerInventoryTest, ConsumeEquippedOnlyTouchesTheEquippedStack) {
    Player player = make_player();
    player.add_item(ItemType::STRAWBERRY, 3, 0);
    player.add_item(ItemType::STRAWBERRY, 3, 4);

    player.select_slot(1);
    ASSERT_EQ(player.consume_equipped(), true);

    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, 0), 3);
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, 4), 2);
}

// Las herramientas no se consumen: el enunciado dice que no salen del
// inventario, asi que un USE_TOOL mal despachado no puede borrar el pico.
TEST(PlayerInventoryTest, ConsumeEquippedNeverSpendsATool) {
    Player player = make_player();
    for (ItemType tool: STARTING_TOOLS) {
        ASSERT_EQ(player.add_item(tool, 1), 0u);
    }

    for (uint8_t slot = 0; slot < STARTING_TOOLS.size(); ++slot) {
        player.select_slot(slot);
        EXPECT_FALSE(player.consume_equipped()) << "slot " << static_cast<int>(slot);
        EXPECT_EQ(player.get_current_tool(), STARTING_TOOLS[slot]);
    }
}

// remove_item con calidad minima saca solo de las pilas que la cumplen: es lo
// que usan las donaciones al centro comunitario, que piden cierta calidad.
TEST(PlayerInventoryTest, RemoveItemWithAMinimumQualityIgnoresTheWorseStacks) {
    Player player = make_player();
    ASSERT_EQ(player.add_item(ItemType::STRAWBERRY, 5, static_cast<uint8_t>(Quality::BASE)), 0u);
    ASSERT_EQ(player.add_item(ItemType::STRAWBERRY, 4, static_cast<uint8_t>(Quality::AMAZING)), 0u);

    // Solo las 4 buenas cuentan para el minimo pedido.
    EXPECT_EQ(player.count_item(ItemType::STRAWBERRY), 9u);
    EXPECT_EQ(player.count_item(ItemType::STRAWBERRY, Quality::AMAZING), 4u);

    // Pedir mas de las que cumplen falla y no toca nada, aunque en total haya.
    EXPECT_FALSE(player.remove_item(ItemType::STRAWBERRY, 5, Quality::AMAZING));
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, static_cast<uint8_t>(Quality::AMAZING)), 4);
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, static_cast<uint8_t>(Quality::BASE)), 5);

    EXPECT_TRUE(player.remove_item(ItemType::STRAWBERRY, 3, Quality::AMAZING));

    // Salieron de la pila buena y la basica quedo intacta.
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, static_cast<uint8_t>(Quality::AMAZING)), 1);
    EXPECT_EQ(total_of(player, ItemType::STRAWBERRY, static_cast<uint8_t>(Quality::BASE)), 5);
}

// El enunciado pide media velocidad con energia al 10%, y el dano reducido
// solo cuando la vida esta al 20%.
TEST(PlayerVitalsTest, LowEnergyHalvesSpeedButKeepsDamage) {
    Player rested = make_player();
    rested.set_move_input(MoveInput{1, 0});
    const float full_step = rested.next_position(1.0f).x - rested.position().x;

    Player tired = make_player();
    tired.set_energy(10);
    tired.set_move_input(MoveInput{1, 0});
    const float tired_step = tired.next_position(1.0f).x - tired.position().x;

    EXPECT_FLOAT_EQ(tired_step, full_step / 2.0f);
    EXPECT_EQ(tired.get_damage(), 4u);
}

TEST(PlayerVitalsTest, BadlyHurtHalvesDamage) {
    Player player = make_player();
    player.set_health(20);

    EXPECT_EQ(player.get_damage(), 2u);
}
