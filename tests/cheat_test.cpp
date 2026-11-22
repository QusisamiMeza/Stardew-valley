#include <gtest/gtest.h>

#include "game/cheat_manager.h"
#include "game/world.h"
#include "map/map_parser.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

class CheatTest: public ::testing::Test {
protected:
    // Vive mas que cada World del test: World guarda una referencia.
    GameEventLog event_log;
    MapParser parser;

    Map load_default_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

    World make_world() {
        World world(load_default_map(), event_log);
        world.add_player(1, "ana");
        return world;
    }
};

TEST_F(CheatTest, SetHealthModifiesPlayerHealth) {
    World world = make_world();
    CheatManager cheat_manager(world);

    cheat_manager.handle(1, Cheat{CheatType::SET_HEALTH, 50});

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    EXPECT_EQ(player->to_snapshot().health_percent, 50);
}

TEST_F(CheatTest, SetHealthZeroMakesPlayerUnconscious) {
    World world = make_world();
    CheatManager cheat_manager(world);

    cheat_manager.handle(1, Cheat{CheatType::SET_HEALTH, 0});

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    EXPECT_EQ(player->to_snapshot().health_percent, 0);
    EXPECT_TRUE(player->is_unconscious());
}

TEST_F(CheatTest, SetEnergyModifiesPlayerEnergy) {
    World world = make_world();
    CheatManager cheat_manager(world);

    cheat_manager.handle(1, Cheat{CheatType::SET_ENERGY, 10});

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    EXPECT_EQ(player->to_snapshot().energy_percent, 10);
}

TEST_F(CheatTest, AddAndSubtractGold) {
    World world = make_world();
    CheatManager cheat_manager(world);

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    // El jugador entra con oro aleatorio (enunciado: entre 0 y 100), asi que el
    // cheat se verifica por el delta y no por un valor absoluto.
    const uint32_t initial = player->get_gold();
    ASSERT_LE(initial, 100u);

    cheat_manager.handle(1, Cheat{CheatType::ADD_GOLD, 500});
    EXPECT_EQ(player->get_gold(), initial + 500);

    cheat_manager.handle(1, Cheat{CheatType::ADD_GOLD, -200});
    EXPECT_EQ(player->get_gold(), initial + 300);

    cheat_manager.handle(1, Cheat{CheatType::ADD_GOLD, -1000});
    EXPECT_EQ(player->get_gold(), 0u);
}

TEST_F(CheatTest, WaterAllCropsWatersAllTilledTiles) {
    World world = make_world();
    CheatManager cheat_manager(world);

    world.apply_action(1, Action{.type = ActionType::SELECT_SLOT,
                                 .target_x = 0.0f,
                                 .target_y = 0.0f,
                                 .target_entity_id = 0,
                                 .item_slot = 2});
    world.apply_action(1, Action{.type = ActionType::USE_TOOL,
                                 .target_x = 0.0f,
                                 .target_y = 0.0f,
                                 .target_entity_id = 0,
                                 .item_slot = 0});

    cheat_manager.handle(1, Cheat{CheatType::WATER_ALL_CROPS, 0});

    WorldSnapshot snapshot;
    world.fill_snapshot(snapshot);
    for (const auto& tile: snapshot.modified_tiles) {
        EXPECT_TRUE(tile.is_watered);
    }
}

TEST_F(CheatTest, UnknownPlayerOrStubCheatsDoNotCrash) {
    World world = make_world();
    CheatManager cheat_manager(world);

    EXPECT_NO_THROW(cheat_manager.handle(999, Cheat{CheatType::SET_HEALTH, 10}));
    EXPECT_NO_THROW(cheat_manager.handle(1, Cheat{CheatType::FEED_ALL_ANIMALS, 0}));
    EXPECT_NO_THROW(cheat_manager.handle(1, Cheat{CheatType::COMPLETE_BUNDLE, 1}));
    EXPECT_NO_THROW(cheat_manager.handle(1, Cheat{CheatType::COMPLETE_ALL_BUNDLES, 0}));
    EXPECT_NO_THROW(cheat_manager.handle(1, Cheat{CheatType::ADVANCE_DUNGEON_LEVEL, 1}));
}

TEST_F(CheatTest, FeedAllAnimalsMakesAnimalsReady) {
    World world = make_world();
    CheatManager cheat_manager(world);

    world.get_farm().add_animal(AnimalType::COW);
    ASSERT_FALSE(world.get_farm().get_animals().empty());
    EXPECT_FALSE(world.get_farm().get_animals()[0].is_ready());

    cheat_manager.handle(1, Cheat{CheatType::FEED_ALL_ANIMALS, 0});
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}
