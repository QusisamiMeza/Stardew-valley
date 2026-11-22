#include "game/farm/chest.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "game/farm/chest_system.h"
#include "game/farm/farm.h"
#include "game/housing/bed_manager.h"
#include "game/player.h"
#include "game/player_registry.h"
#include "game/utils/item_container.h"
#include "game/utils/position.h"
#include "game/utils/tile_pos.h"
#include "game/world.h"
#include "map/map.h"
#include "map/map_parser.h"

#include "default_map_zones.h"

namespace {

const uint32_t HERO_ID = 1;
const uint16_t ENERGY_COST = 2;
// Slot donde cae el primer objeto que se le da a un jugador recien creado.
const uint8_t FIRST_SLOT = 0;

// Tipos y calidades para armar pilas distintas que llenen slots.
const std::array<uint8_t, 5> QUALITIES = {0, 1, 2, 3, 4};
const std::array<ItemType, 6> STACKABLE = {ItemType::COAL, ItemType::LAPIS, ItemType::SILVER,
                                           ItemType::GOLD, ItemType::MILK,  ItemType::EGG};

Map load_test_map() { return MapParser().load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

Position center_of(TilePos tile) {
    return Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 0.5f);
}

TilePos right_of(TilePos tile) { return TilePos{static_cast<uint16_t>(tile.x + 1), tile.y}; }

// Transitable y sin ninguna entidad encima (ni portal ni cama).
bool is_free(const Zone& zone, uint16_t x, uint16_t y) {
    return !zone.is_solid_at(x, y) && !zone.is_occupied_at(x, y) &&
           zone.find_entity_at(EntityKind::PORTAL, x, y) == nullptr &&
           zone.find_entity_at(EntityKind::BED, x, y) == nullptr;
}

// Una celda libre (y no protegida) con otra libre a su derecha, para el cofre y el jugador.
std::optional<TilePos> find_free_pair(const Farm& farm, const Zone& zone) {
    for (uint16_t y = 1; y + 1 < zone.height(); ++y) {
        for (uint16_t x = 1; x + 2 < zone.width(); ++x) {
            if (is_free(zone, x, y) && !farm.is_protected_cell(zone, TilePos{x, y}) &&
                is_free(zone, x + 1, y)) {
                return TilePos{x, y};
            }
        }
    }
    return std::nullopt;
}

std::optional<TilePos> find_solid(const Zone& zone) {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (zone.is_solid_at(x, y)) {
                return TilePos{x, y};
            }
        }
    }
    return std::nullopt;
}

std::optional<TilePos> find_entity(const Zone& zone, EntityKind kind) {
    const EntitySpawn* entity = zone.find_entity(kind);
    if (entity == nullptr) {
        return std::nullopt;
    }
    return TilePos{tile_coord(entity->x), tile_coord(entity->y)};
}

// Llena los 30 slots de un cofre con pilas completas y distintas.
void fill_completely(ItemContainer& items) {
    for (ItemType type: STACKABLE) {
        for (uint8_t quality: QUALITIES) {
            ASSERT_EQ(items.add_item(type, MAX_UNITS, quality), 0u);
        }
    }
}

class ChestSystemTest: public ::testing::Test {
protected:
    Map map = load_test_map();
    Zone* house = nullptr;
    Farm farm;
    PlayerRegistry players;
    ChestSystem chests;
    // El cofre va en chest_tile y el jugador se para en la celda de al lado.
    TilePos chest_tile{0, 0};

    void SetUp() override {
        house = map.find_zone(default_map::ZONE_HOUSE);
        ASSERT_NE(house, nullptr);
        BedManager bed_manager;
        bed_manager.initialize(house);
        farm.configure_house_zone(*house);
        farm.configure_protected_tiles(map, bed_manager);
        const std::optional<TilePos> pair = find_free_pair(farm, *house);
        ASSERT_TRUE(pair.has_value()) << "La casa no tiene dos celdas libres juntas";
        chest_tile = *pair;

        players.add(Player(HERO_ID, "hero", PlayerAppearance{}, house->id(),
                           center_of(right_of(chest_tile))));
    }

    Player& hero() { return *players.find(HERO_ID); }

    // Le da un cofre al jugador (queda en el slot equipado, porque el jugador
    // del fixture arranca sin nada) y lo coloca.
    Chest& placed_chest() {
        hero().add_item(ItemType::CHEST, 1);
        EXPECT_TRUE(chests.place(farm, hero(), players, *house, chest_tile, ENERGY_COST));
        return *farm.chest_at(house->id(), chest_tile);
    }

    // Llena ocho de los nueve slots del jugador con pilas completas y
    // distintas, para dejar un solo slot libre.
    void fill_all_but_one_slot() {
        for (std::size_t i = 0; i + 1 < INVENTORY_SIZE; ++i) {
            const ItemType type = STACKABLE[i % STACKABLE.size()];
            const uint8_t quality = QUALITIES[i / STACKABLE.size()];
            ASSERT_EQ(hero().add_item(type, MAX_UNITS, quality), 0u);
        }
    }
};

}  // namespace

TEST_F(ChestSystemTest, APlayerCanPlaceAChestInTheHouse) {
    hero().add_item(ItemType::CHEST, 1);
    const uint16_t energy_before = hero().get_energy();

    EXPECT_TRUE(chests.place(farm, hero(), players, *house, chest_tile, ENERGY_COST));

    const Chest* chest = farm.chest_at(house->id(), chest_tile);
    ASSERT_NE(chest, nullptr);
    EXPECT_EQ(chest->get_tile(), chest_tile);
    EXPECT_EQ(chest->get_zone_id(), house->id());
    // El cofre sale del inventario y la energia se cobra una vez.
    EXPECT_EQ(hero().count_item(ItemType::CHEST), 0u);
    EXPECT_EQ(hero().get_energy(), energy_before - ENERGY_COST);
}

TEST_F(ChestSystemTest, APlayerCanDepositItemsInTheChest) {
    Chest& chest = placed_chest();
    hero().add_item(ItemType::STRAWBERRY, 12, 2);

    EXPECT_TRUE(chests.deposit(farm, hero(), *house, chest_tile, FIRST_SLOT));

    // La pila entera pasa al cofre con su calidad.
    EXPECT_EQ(hero().count_item(ItemType::STRAWBERRY), 0u);
    const InventorySlot& stored = chest.get_items().slot_at(0);
    EXPECT_EQ(stored.type, ItemType::STRAWBERRY);
    EXPECT_EQ(stored.quantity, 12);
    EXPECT_EQ(stored.quality, 2);
}

TEST_F(ChestSystemTest, APlayerWithdrawsOnlyWhatFitsInItsInventory) {
    Chest& chest = placed_chest();
    chest.get_items().add_item(ItemType::STRAWBERRY, 30, 2);

    // Ocho slots llenos y en el noveno 40 frutillas: entran 10 mas.
    fill_all_but_one_slot();
    ASSERT_EQ(hero().add_item(ItemType::STRAWBERRY, 40, 2), 0u);
    ASSERT_EQ(hero().available_space_for(ItemType::STRAWBERRY, 2), 10u);

    EXPECT_TRUE(chests.withdraw(farm, hero(), *house, chest_tile, 0));

    // Se lleva las 10 que entran y las otras 20 se quedan en el cofre.
    EXPECT_EQ(hero().count_item(ItemType::STRAWBERRY), MAX_UNITS);
    EXPECT_EQ(chest.get_items().count_item(ItemType::STRAWBERRY), 20u);

    // Sin lugar no se saca nada: el cofre queda igual.
    ASSERT_EQ(hero().available_space_for(ItemType::STRAWBERRY, 2), 0u);
    EXPECT_FALSE(chests.withdraw(farm, hero(), *house, chest_tile, 0));
    EXPECT_EQ(chest.get_items().count_item(ItemType::STRAWBERRY), 20u);
}

TEST_F(ChestSystemTest, TakeFromSlotTakesWhatThereIsAndNothingFromSlotsWithoutItems) {
    hero().add_item(ItemType::MILK, 10, 3);

    // Parte de la pila: se lleva el tipo y la calidad, el resto se queda.
    const InventorySlot part = hero().take_from_slot(FIRST_SLOT, 4);
    EXPECT_EQ(part.type, ItemType::MILK);
    EXPECT_EQ(part.quantity, 4);
    EXPECT_EQ(part.quality, 3);
    EXPECT_EQ(hero().count_item(ItemType::MILK), 6u);

    // Pedir de mas saca solo lo que queda y deja el slot vacio.
    EXPECT_EQ(hero().take_from_slot(FIRST_SLOT, 99).quantity, 6);
    EXPECT_EQ(hero().get_slot(FIRST_SLOT).type, ItemType::NONE);

    // Slot vacio y slot inexistente: nada.
    EXPECT_EQ(hero().take_from_slot(FIRST_SLOT, 5).quantity, 0);
    EXPECT_EQ(hero().take_from_slot(INVENTORY_SIZE, 5).quantity, 0);
}

TEST_F(ChestSystemTest, ARejectedPlacementKeepsTheChestAndTheEnergy) {
    const std::optional<TilePos> solid = find_solid(*house);
    const std::optional<TilePos> portal = find_entity(*house, EntityKind::PORTAL);
    const std::optional<TilePos> bed = find_entity(*house, EntityKind::BED);
    ASSERT_TRUE(solid.has_value());
    ASSERT_TRUE(portal.has_value());
    ASSERT_TRUE(bed.has_value());
    Zone* farm_zone = map.find_zone(default_map::ZONE_FARM);
    ASSERT_NE(farm_zone, nullptr);
    const std::optional<TilePos> free_in_farm = find_free_pair(farm, *farm_zone);
    ASSERT_TRUE(free_in_farm.has_value());

    hero().add_item(ItemType::CHEST, 1);
    const uint16_t energy_before = hero().get_energy();

    // Celdas de la casa donde no se puede apoyar un cofre. La misma regla
    // (ChestSystem::can_place) la usa World::restore_chests.
    const std::array<std::pair<const char*, TilePos>, 4> illegal = {{
            {"celda solida", *solid},
            {"portal de salida", *portal},
            {"cama", *bed},
            {"encima del jugador", right_of(chest_tile)},
    }};
    for (const auto& [label, tile]: illegal) {
        SCOPED_TRACE(label);
        EXPECT_FALSE(chests.place(farm, hero(), players, *house, tile, ENERGY_COST));
    }

    // Fuera de la casa, aunque la celda este libre.
    EXPECT_FALSE(chests.place(farm, hero(), players, *farm_zone, *free_in_farm, ENERGY_COST));

    // Los pies en la celda de al lado pero pegados al borde: la hitbox (0.3
    // hacia cada lado) se mete en la celda del cofre.
    const TilePos next = right_of(chest_tile);
    hero().set_position(
            Position(static_cast<float>(next.x) + 0.1f, static_cast<float>(next.y) + 0.5f));
    EXPECT_FALSE(chests.place(farm, hero(), players, *house, chest_tile, ENERGY_COST));

    // Ningun rechazo consumio el cofre ni cobro energia.
    EXPECT_TRUE(farm.chests().empty());
    EXPECT_EQ(hero().count_item(ItemType::CHEST), 1u);
    EXPECT_EQ(hero().get_energy(), energy_before);

    // Y sobre un cofre ya colocado no entra un segundo. El jugador vuelve al
    // centro de su celda para que su hitbox no sea la que rechaza.
    hero().set_position(center_of(next));
    placed_chest();
    // Le queda el cofre que ningun rechazo le consumio, y sigue equipado.
    ASSERT_EQ(hero().count_item(ItemType::CHEST), 1u);
    EXPECT_FALSE(chests.place(farm, hero(), players, *house, chest_tile, ENERGY_COST));
    EXPECT_EQ(farm.chests().size(), 1u);
    EXPECT_EQ(hero().count_item(ItemType::CHEST), 1u);
}

TEST_F(ChestSystemTest, DepositMovesOnlyWhatFitsInTheChestAndNeverATool) {
    Chest& chest = placed_chest();
    fill_completely(chest.get_items());

    // Cofre lleno: la pila se queda entera con el jugador.
    hero().add_item(ItemType::POTATO, 8);
    EXPECT_FALSE(chests.deposit(farm, hero(), *house, chest_tile, FIRST_SLOT));
    EXPECT_EQ(hero().count_item(ItemType::POTATO), 8u);

    // Se hace lugar para 10 unidades de carbon de calidad 0, y nada mas.
    chest.get_items().take_from_slot(0, 10);
    ASSERT_EQ(chest.get_items().available_space_for(ItemType::COAL, 0), 10u);
    hero().add_item(ItemType::COAL, 30);
    const uint8_t coal_slot = 1;
    ASSERT_EQ(hero().get_slot(coal_slot).type, ItemType::COAL);

    EXPECT_TRUE(chests.deposit(farm, hero(), *house, chest_tile, coal_slot));

    EXPECT_EQ(hero().count_item(ItemType::COAL), 20u);
    EXPECT_EQ(chest.get_items().slot_at(0).quantity, MAX_UNITS);

    // Las herramientas no se guardan: no hay forma de conseguir otra.
    hero().add_item(ItemType::HOE, 1);
    const uint8_t hoe_slot = 2;
    ASSERT_EQ(hero().get_slot(hoe_slot).type, ItemType::HOE);
    EXPECT_FALSE(chests.deposit(farm, hero(), *house, chest_tile, hoe_slot));
    EXPECT_EQ(hero().count_item(ItemType::HOE), 1u);
}

TEST_F(ChestSystemTest, RestoreChestsRejectsInvalidEntries) {
    const std::optional<TilePos> solid = find_solid(*house);
    const std::optional<TilePos> portal = find_entity(*house, EntityKind::PORTAL);
    const std::optional<TilePos> bed = find_entity(*house, EntityKind::BED);
    ASSERT_TRUE(solid.has_value());
    ASSERT_TRUE(portal.has_value());
    ASSERT_TRUE(bed.has_value());

    Zone* farm_zone = map.find_zone(default_map::ZONE_FARM);
    ASSERT_NE(farm_zone, nullptr);
    const std::optional<TilePos> free_in_farm = find_free_pair(farm, *farm_zone);
    ASSERT_TRUE(free_in_farm.has_value());

    GameEventLog event_log;
    World world(map, event_log);
    const std::vector<InventorySlot> valid_slots = {{ItemType::GOLD, 5, 0}};
    const std::vector<InventorySlot> duplicate_slots = {{ItemType::COAL, 9, 0}};

    const std::vector<ChestSave> saved = {
            ChestSave{house->id(), solid->x, solid->y, {}},
            ChestSave{house->id(), portal->x, portal->y, {}},
            ChestSave{house->id(), bed->x, bed->y, {}},
            ChestSave{farm_zone->id(), free_in_farm->x, free_in_farm->y, {}},
            ChestSave{999, 2, 2, {}},
            ChestSave{house->id(), chest_tile.x, chest_tile.y, valid_slots},
            ChestSave{house->id(), chest_tile.x, chest_tile.y, duplicate_slots},
    };

    world.restore_chests(saved);

    ASSERT_EQ(world.get_farm().chests().size(), 1u);
    const Chest* restored = world.get_farm().chest_at(house->id(), chest_tile);
    ASSERT_NE(restored, nullptr);
    EXPECT_EQ(restored->get_items().count_item(ItemType::GOLD), 5u);
    EXPECT_EQ(restored->get_items().count_item(ItemType::COAL), 0u);
}
