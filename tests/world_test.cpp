#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <utility>

#include "game/player.h"
#include "game/utils/position.h"
#include "game/world.h"
#include "map/map.h"
#include "map/map_parser.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

class WorldTest : public ::testing::Test {
protected:
    MapParser parser;

    Map load_default_map() {
        return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
    }

    World make_world() {
        World world(load_default_map());
        world.add_player(1, "ana");
        return std::move(world);
    }

    void walk(World& world, uint32_t id, float dir_x, float dir_y, float seconds) {
        world.apply_command(id, MoveInput{.dir_x = dir_x, .dir_y = dir_y});
        int ticks = static_cast<int>(seconds / 0.016f);
        for (int i = 0; i < ticks; ++i) {
            world.update(0.016f);
        }
    }
};

TEST_F(WorldTest, PlayerSpawnsInFarmSpawnPoint) {
    World world = make_world();

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 0u);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
    EXPECT_FLOAT_EQ(ana->position().y, 8.5f);
}

TEST_F(WorldTest, PlayerDoesNotCrossSolidBorder) {
    World world = make_world();

    walk(world, 1, 0.0f, -1.0f, 5.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().y, 1.0f);
    EXPECT_LT(ana->position().y, 2.0f);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
}

TEST_F(WorldTest, PlayerSlidesAlongSolidWall) {
    World world = make_world();

    walk(world, 1, -1.0f, 1.0f, 3.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().x, 1.0f);
    EXPECT_LT(ana->position().x, 2.0f);
    EXPECT_GT(ana->position().y, 10.0f);
}

TEST_F(WorldTest, PortalTeleportsToTownWithoutBouncingBack) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 1u);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    EXPECT_GE(ana->position().y, 2.5f);
    EXPECT_LT(ana->position().y, 3.0f);

    walk(world, 1, 0.0f, 0.0f, 2.0f);
    EXPECT_EQ(ana->zone_id(), 1u);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    EXPECT_LT(ana->position().y, 3.0f);
}

TEST_F(WorldTest, PortalFromTownToDungeon) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);
    walk(world, 1, 1.0f, 0.0f, 1.0f);
    walk(world, 1, 0.0f, 1.0f, 2.3f);
    walk(world, 1, -1.0f, 0.0f, 1.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 2u);
    EXPECT_FLOAT_EQ(ana->position().y, 1.5f);
    EXPECT_GE(ana->position().x, 1.0f);
    EXPECT_LT(ana->position().x, 1.6f);

    walk(world, 1, 0.0f, 0.0f, 1.0f);
    EXPECT_EQ(ana->zone_id(), 2u);
}

TEST_F(WorldTest, SetMapIsIgnoredWithPlayersInside) {
    World world = make_world();
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_FALSE(world.set_map(other));

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 0u);
}

TEST_F(WorldTest, SetMapReplacesEmptyWorldMap) {
    World world(load_default_map());
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_TRUE(world.set_map(other));
    EXPECT_EQ(world.player_count(), 0u);
}