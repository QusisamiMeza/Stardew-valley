#include "game/day_end_vote.h"

#include <string>

#include <gtest/gtest.h>

#include "game/world.h"
#include "map/map_parser.h"

TEST(DayEndVoteTest, RequiresConfirmationFromEveryConnectedPlayer) {
    GameEventLog events;
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    ASSERT_TRUE(world.add_player(1, "ana"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    DayEndVote vote;
    EXPECT_FALSE(vote.all_confirmed(world.get_players()));

    vote.confirm(1);
    EXPECT_FALSE(vote.all_confirmed(world.get_players()));

    vote.confirm(2);
    EXPECT_TRUE(vote.all_confirmed(world.get_players()));

    vote.clear();
    EXPECT_FALSE(vote.all_confirmed(world.get_players()));
}

TEST(DayEndVoteTest, AbsentPlayersDoNotBlockAndReconnectedIdsMustVote) {
    GameEventLog events;
    MapParser parser;
    World world(parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"), events);
    ASSERT_TRUE(world.add_player(1, "ana"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    DayEndVote vote;
    vote.confirm(1);
    vote.confirm(2);
    EXPECT_TRUE(vote.all_confirmed(world.get_players()));

    world.remove_player(2);
    EXPECT_TRUE(vote.all_confirmed(world.get_players()));

    ASSERT_TRUE(world.add_player(3, "carol"));
    EXPECT_FALSE(vote.all_confirmed(world.get_players()));
}
