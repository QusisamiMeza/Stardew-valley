#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "game/town/community_center.h"
#include "game/victory/victory_manager.h"
#include "game/victory/victory_notifier.h"
#include "game/world.h"
#include "map/map_parser.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

class MockVictoryNotifier: public VictoryNotifier {
public:
    uint32_t global_notifications = 0;
    uint32_t player_notifications = 0;
    uint32_t last_client_id = 0;

    void notify_victory() override { global_notifications++; }

    void notify_player(uint32_t client_id) override {
        player_notifications++;
        last_client_id = client_id;
    }
};

TEST(VictoryTest, DoesNotNotifyWhenCommunityCenterIsIncomplete) {
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"));
    CommunityCenter& center = world.get_town().get_community_center();

    MockVictoryNotifier notifier;
    VictoryManager manager(center, notifier);

    manager.check_victory();

    EXPECT_FALSE(manager.has_won());
    EXPECT_EQ(notifier.global_notifications, 0u);
}

TEST(VictoryTest, NotifiesOnceAfterCompletionAndStaysIdempotent) {
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"));
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    MockVictoryNotifier notifier;
    VictoryManager manager(center, notifier);

    manager.check_victory();
    EXPECT_FALSE(manager.has_won());
    EXPECT_EQ(notifier.global_notifications, 0u);

    center.complete_all_bundles(context);
    EXPECT_TRUE(center.is_completed());

    manager.check_victory();
    EXPECT_TRUE(manager.has_won());
    EXPECT_EQ(notifier.global_notifications, 1u);

    for (int tick = 0; tick < 100; ++tick) {
        manager.check_victory();
    }

    EXPECT_EQ(notifier.global_notifications, 1u);
}

TEST(VictoryTest, LateJoinerGetsNotifiedOnlyAfterVictory) {
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"));
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    MockVictoryNotifier notifier;
    VictoryManager manager(center, notifier);

    manager.notify_late_joiner(10);
    EXPECT_EQ(notifier.player_notifications, 0u);

    center.complete_all_bundles(context);
    manager.check_victory();
    ASSERT_TRUE(manager.has_won());

    manager.notify_late_joiner(42);
    EXPECT_EQ(notifier.player_notifications, 1u);
    EXPECT_EQ(notifier.last_client_id, 42u);
}

TEST(VictoryTest, CompletingAllBundlesThroughWorldTriggersVictory) {
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"));
    CommunityCenter& center = world.get_town().get_community_center();

    MockVictoryNotifier notifier;
    VictoryManager manager(center, notifier);

    world.complete_all_bundles();
    manager.check_victory();

    EXPECT_TRUE(manager.has_won());
    EXPECT_EQ(notifier.global_notifications, 1u);
}
