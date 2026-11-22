#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "game/town/community_center.h"
#include "game/victory/victory_manager.h"
#include "game/world.h"
#include "map/map_parser.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

TEST(VictoryTest, DoesNotWinWhenCommunityCenterIsIncomplete) {
    MapParser parser;
    GameEventLog events;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    CommunityCenter& center = world.get_town().get_community_center();

    VictoryManager manager(center, events);

    manager.check_victory();

    EXPECT_FALSE(manager.has_won());
}

TEST(VictoryTest, WinsOnceAfterCompletionAndStaysIdempotent) {
    MapParser parser;
    GameEventLog events;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    VictoryManager manager(center, events);

    manager.check_victory();
    EXPECT_FALSE(manager.has_won());

    center.complete_all_bundles(context);
    EXPECT_TRUE(center.is_completed());

    events.take();  // Descarta los BUNDLE_COMPLETED.
    manager.check_victory();
    EXPECT_TRUE(manager.has_won());

    for (int tick = 0; tick < 100; ++tick) {
        manager.check_victory();
    }

    const std::vector<GameEvent> recorded = events.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::GAME_WON);
}

TEST(VictoryTest, RecordsGameWonEventOnlyOnce) {
    MapParser parser;
    GameEventLog events;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    VictoryManager manager(center, events);

    manager.check_victory();
    EXPECT_TRUE(events.take().empty());

    center.complete_all_bundles(context);
    events.take();
    manager.check_victory();
    manager.check_victory();

    const std::vector<GameEvent> recorded = events.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::GAME_WON);
}

TEST(VictoryTest, CompletingAllBundlesThroughWorldTriggersVictory) {
    MapParser parser;
    GameEventLog events;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    CommunityCenter& center = world.get_town().get_community_center();

    VictoryManager manager(center, events);

    world.complete_all_bundles();
    manager.check_victory();

    EXPECT_TRUE(manager.has_won());

    bool game_won_recorded = false;
    for (const GameEvent& event: events.take()) {
        game_won_recorded = game_won_recorded || event.type == GameEventType::GAME_WON;
    }
    EXPECT_TRUE(game_won_recorded);
}
