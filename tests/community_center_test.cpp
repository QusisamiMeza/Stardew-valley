#include "game/town/community_center.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "game/cheat_manager.h"
#include "game/town/bundle.h"
#include "game/town/community_room.h"
#include "game/world.h"
#include "map/map_parser.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

class CommunityCenterTest: public ::testing::Test {
protected:
    // Vive mas que cada World del test: World guarda una referencia.
    GameEventLog event_log;
    MapParser parser;

    Map load_default_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

    World make_world_with_players() {
        World world(load_default_map(), event_log);
        world.add_player(1, "Ana");
        world.add_player(2, "Beto");
        world.add_player(3, "Carlos");
        return world;
    }
};

TEST_F(CommunityCenterTest, CropsBundleRequiresAmazingOrPerfectQuality) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    // Donating BASE or GOOD quality fails
    EXPECT_FALSE(
            center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 1, Quality::BASE, context));
    EXPECT_FALSE(
            center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 1, Quality::GOOD, context));

    // Donating AMAZING quality succeeds
    EXPECT_TRUE(center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 2, Quality::AMAZING,
                                   context));
    // Donating PERFECT quality succeeds
    EXPECT_TRUE(center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 1, Quality::PERFECT,
                                   context));

    // Cannot donate more than required (3)
    EXPECT_FALSE(center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 1, Quality::AMAZING,
                                    context));
}

TEST_F(CommunityCenterTest, CropsBundleCompletionAwardsSeedsToAllPlayers) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 3, Quality::AMAZING, context);
    center.donate_item(BundleType::CROPS, ItemType::GREEN_ONION, 3, Quality::AMAZING, context);
    center.donate_item(BundleType::CROPS, ItemType::POTATO, 3, Quality::PERFECT, context);

    Bundle* crops_bundle = center.find_bundle(BundleType::CROPS);
    ASSERT_NE(crops_bundle, nullptr);
    EXPECT_FALSE(crops_bundle->is_completed());

    center.donate_item(BundleType::CROPS, ItemType::PUMPKIN, 3, Quality::PERFECT, context);
    EXPECT_TRUE(crops_bundle->is_completed());

    // Every player receives 5 of each seed, stacking into their starting seed slots
    for (uint32_t player_id = 1; player_id <= 3; ++player_id) {
        Player* player = world.player(player_id);
        ASSERT_NE(player, nullptr);
        Inventory inventory = player->to_inventory();
        EXPECT_EQ(inventory.slots[4].type, ItemType::STRAWBERRY_SEED);
        EXPECT_EQ(inventory.slots[4].quantity, 10);
        EXPECT_EQ(inventory.slots[5].type, ItemType::GREEN_ONION_SEED);
        EXPECT_EQ(inventory.slots[5].quantity, 10);
        EXPECT_EQ(inventory.slots[6].type, ItemType::POTATO_SEED);
        EXPECT_EQ(inventory.slots[6].quantity, 10);
        EXPECT_EQ(inventory.slots[7].type, ItemType::PUMPKIN_SEED);
        EXPECT_EQ(inventory.slots[7].quantity, 10);
    }
}

TEST_F(CommunityCenterTest, CompletingABundleRecordsBundleCompletedEventOnce) {
    World world = make_world_with_players();
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 3, Quality::AMAZING, context);
    center.donate_item(BundleType::CROPS, ItemType::GREEN_ONION, 3, Quality::AMAZING, context);
    center.donate_item(BundleType::CROPS, ItemType::POTATO, 3, Quality::PERFECT, context);
    const std::vector<GameEvent> before_completion = event_log.take();

    center.donate_item(BundleType::CROPS, ItemType::PUMPKIN, 3, Quality::PERFECT, context);
    center.complete_bundle(BundleType::CROPS, context);
    const std::vector<GameEvent> after_completion = event_log.take();

    EXPECT_TRUE(before_completion.empty());
    ASSERT_EQ(after_completion.size(), 1u);
    EXPECT_EQ(after_completion[0].type, GameEventType::BUNDLE_COMPLETED);
}

TEST_F(CommunityCenterTest, MetalsBundleAwardsGoldToAllPlayers) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    const uint32_t initial_gold_1 = world.player(1)->get_gold();
    const uint32_t initial_gold_2 = world.player(2)->get_gold();
    const uint32_t initial_gold_3 = world.player(3)->get_gold();

    center.donate_item(BundleType::METALS, ItemType::COAL, 10, Quality::BASE, context);
    center.donate_item(BundleType::METALS, ItemType::LAPIS, 7, Quality::BASE, context);
    center.donate_item(BundleType::METALS, ItemType::SILVER, 5, Quality::BASE, context);
    center.donate_item(BundleType::METALS, ItemType::GOLD, 3, Quality::BASE, context);

    Bundle* metals_bundle = center.find_bundle(BundleType::METALS);
    ASSERT_NE(metals_bundle, nullptr);
    EXPECT_TRUE(metals_bundle->is_completed());

    EXPECT_EQ(world.player(1)->get_gold(), initial_gold_1 + 500);
    EXPECT_EQ(world.player(2)->get_gold(), initial_gold_2 + 500);
    EXPECT_EQ(world.player(3)->get_gold(), initial_gold_3 + 500);
}

TEST_F(CommunityCenterTest, AnimalProductsBundleAddsCowAndHensToFarm) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    EXPECT_EQ(world.get_farm().animal_count(AnimalType::COW), 0);
    EXPECT_EQ(world.get_farm().animal_count(AnimalType::HEN), 0);

    center.donate_item(BundleType::ANIMAL_PRODUCTS, ItemType::MILK, 5, Quality::BASE, context);
    center.donate_item(BundleType::ANIMAL_PRODUCTS, ItemType::EGG, 10, Quality::BASE, context);

    Bundle* animal_bundle = center.find_bundle(BundleType::ANIMAL_PRODUCTS);
    ASSERT_NE(animal_bundle, nullptr);
    EXPECT_TRUE(animal_bundle->is_completed());

    EXPECT_EQ(world.get_farm().animal_count(AnimalType::COW), 1);
    EXPECT_EQ(world.get_farm().animal_count(AnimalType::HEN), 2);
}

TEST_F(CommunityCenterTest, MoneyBundleDonationsAndNextDayMarketBonus) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    EXPECT_FALSE(town.is_market_bonus_active());

    // Donate 4000 gold
    EXPECT_TRUE(center.donate_gold(4000, context));
    Bundle* money_bundle = center.find_bundle(BundleType::MONEY);
    ASSERT_NE(money_bundle, nullptr);
    EXPECT_FALSE(money_bundle->is_completed());

    // Donate remaining 6000 gold
    EXPECT_TRUE(center.donate_gold(6000, context));
    EXPECT_TRUE(money_bundle->is_completed());

    // Bonus is pending for the NEXT day, not active today
    EXPECT_FALSE(town.is_market_bonus_active());

    // Advance day
    world.advance_day();
    EXPECT_TRUE(town.is_market_bonus_active());

    // After that day passes, bonus expires
    world.advance_day();
    EXPECT_FALSE(town.is_market_bonus_active());
}

TEST_F(CommunityCenterTest, MarketBonusAffectsAllMerchantsNextDayAndExpires) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->add_gold(15000);

    Merchant* pierre = town.find_merchant("pierre");
    Merchant* robin = town.find_merchant("robin");
    Merchant* clint = town.find_merchant("clint");
    ASSERT_NE(pierre, nullptr);
    ASSERT_NE(robin, nullptr);
    ASSERT_NE(clint, nullptr);

    EXPECT_TRUE(center.donate_gold(10000, context));
    EXPECT_FALSE(town.is_market_bonus_active());

    // Today prices are normal: Clint coal sell price is 10
    ASSERT_EQ(player->add_item(ItemType::COAL, 1), 0u);
    EXPECT_NE(clint->handle_command(*player, "/vender", "carbon 1").find("10 de oro"),
              std::string::npos);

    // Advance to next day: bonus active
    world.advance_day();
    EXPECT_TRUE(town.is_market_bonus_active());

    // Clint coal sell price is doubled to 20
    ASSERT_EQ(player->add_item(ItemType::COAL, 1), 0u);
    EXPECT_NE(clint->handle_command(*player, "/vender", "carbon 1").find("20 de oro"),
              std::string::npos);

    // Robin arbusto buy price is halved to 25 (Robin rotates to page 1)
    EXPECT_NE(robin->handle_command(*player, "/comprar", "arbusto 1").find("25 de oro"),
              std::string::npos);
    // La compra ocupa el ultimo slot del inventario; hay que liberarlo antes
    // de seguir cargando items o los add_item siguientes fallarian en silencio.
    player->remove_item(ItemType::FURNITURE_SHRUB, 1);

    // Pierre crop sell price is doubled (Base 25 * 2 = 50)
    ASSERT_EQ(player->add_item(ItemType::STRAWBERRY, 1, static_cast<uint8_t>(Quality::BASE)), 0u);
    EXPECT_NE(pierre->handle_command(*player, "/vender", "frutilla 1").find("50 de oro"),
              std::string::npos);

    // Advance another day: bonus expires
    world.advance_day();
    EXPECT_FALSE(town.is_market_bonus_active());

    ASSERT_EQ(player->add_item(ItemType::COAL, 1), 0u);
    EXPECT_NE(clint->handle_command(*player, "/vender", "carbon 1").find("10 de oro"),
              std::string::npos);
}

TEST_F(CommunityCenterTest, CombatBundleMultiplayerSharedProgressAndVitalityBoost) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    CombatBundle* combat_bundle =
            dynamic_cast<CombatBundle*>(center.find_bundle(BundleType::COMBAT));
    ASSERT_NE(combat_bundle, nullptr);

    const uint16_t initial_max_health = world.player(1)->get_max_health();
    const uint16_t initial_max_energy = world.player(1)->get_max_energy();

    // Player 1 defeats 3 skeletons in consecutive rooms (rooms 1, 2, 3)
    combat_bundle->register_skeleton_kill(1, 1);
    combat_bundle->register_skeleton_kill(1, 2);
    EXPECT_FALSE(combat_bundle->has_skeletons_completed());
    combat_bundle->register_skeleton_kill(1, 3);
    EXPECT_TRUE(combat_bundle->has_skeletons_completed());

    // Player 1 defeats 2 vampires of the same pair (pair_id = 7)
    combat_bundle->register_vampire_kill(1, 7);
    EXPECT_FALSE(combat_bundle->has_vampires_completed());
    combat_bundle->register_vampire_kill(1, 7);
    EXPECT_TRUE(combat_bundle->has_vampires_completed());

    // Player 2 defeats 4 orcs of the same group (group_id = 12)
    combat_bundle->register_orc_kill(2, 12);
    combat_bundle->register_orc_kill(2, 12);
    combat_bundle->register_orc_kill(2, 12);
    EXPECT_FALSE(combat_bundle->has_orcs_completed());
    combat_bundle->register_orc_kill(2, 12);
    EXPECT_TRUE(combat_bundle->has_orcs_completed());

    EXPECT_FALSE(combat_bundle->is_completed());

    // Player 3 survives 1 skull without taking damage in that room
    combat_bundle->register_skull_survived(3);
    EXPECT_TRUE(combat_bundle->has_skull_completed());

    // All conditions completed by team!
    EXPECT_TRUE(combat_bundle->is_completed());

    // Apply reward
    combat_bundle->apply_reward(context);

    // All players received 25% max health and max energy increase
    const uint16_t expected_max_health = initial_max_health + (initial_max_health * 25) / 100;
    const uint16_t expected_max_energy = initial_max_energy + (initial_max_energy * 25) / 100;

    for (uint32_t player_id = 1; player_id <= 3; ++player_id) {
        Player* player = world.player(player_id);
        ASSERT_NE(player, nullptr);
        EXPECT_EQ(player->get_max_health(), expected_max_health);
        EXPECT_EQ(player->get_max_energy(), expected_max_energy);
    }
}

TEST_F(CommunityCenterTest, CommunityRoomCompletionTracking) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    CommunityRoom* pantry = center.find_room(CommunityRoomType::PANTRY);
    ASSERT_NE(pantry, nullptr);
    EXPECT_FALSE(pantry->is_completed());

    // Complete only Crops bundle
    center.complete_bundle(BundleType::CROPS, context);
    EXPECT_FALSE(pantry->is_completed());

    // Complete Animal Products bundle
    center.complete_bundle(BundleType::ANIMAL_PRODUCTS, context);
    EXPECT_TRUE(pantry->is_completed());
}

TEST_F(CommunityCenterTest, CompleteAllBundlesMarksCenterCompleted) {
    World world = make_world_with_players();
    Town& town = world.get_town();
    CommunityCenter& center = town.get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    EXPECT_FALSE(center.is_completed());

    center.complete_all_bundles(context);

    EXPECT_TRUE(center.is_completed());
}

TEST_F(CommunityCenterTest, CheatManagerCanCompleteIndividualAndAllBundles) {
    World world = make_world_with_players();
    CheatManager cheat_manager(world);
    CommunityCenter& center = world.get_town().get_community_center();

    Bundle* crops = center.find_bundle(BundleType::CROPS);
    ASSERT_NE(crops, nullptr);
    EXPECT_FALSE(crops->is_completed());

    // Complete individual bundle cheat
    cheat_manager.handle(
            1, Cheat{CheatType::COMPLETE_BUNDLE, static_cast<int32_t>(BundleType::CROPS)});
    EXPECT_TRUE(crops->is_completed());
    EXPECT_FALSE(center.is_completed());

    // Complete all bundles cheat
    cheat_manager.handle(1, Cheat{CheatType::COMPLETE_ALL_BUNDLES, 0});
    EXPECT_TRUE(center.is_completed());
}

TEST_F(CommunityCenterTest, RegisterEnemyKillThroughCommunityCenterDispatchesCorrectly) {
    World world = make_world_with_players();
    CommunityCenter& center = world.get_town().get_community_center();
    CommunityRewardContext context = world.create_reward_context();

    CombatBundle* combat_bundle =
            dynamic_cast<CombatBundle*>(center.find_bundle(BundleType::COMBAT));
    ASSERT_NE(combat_bundle, nullptr);

    // 4 orcs of the same group
    for (uint32_t i = 0; i < 4; ++i) {
        DeathEvent orc_death{.enemy_id = 10 + i,
                             .type = EnemyType::ORC,
                             .room_level = 1,
                             .spawn_group_id = 50,
                             .player_id = 1,
                             .drops = {}};
        center.register_enemy_kill(orc_death, context);
    }
    EXPECT_TRUE(combat_bundle->has_orcs_completed());

    // 2 vampires of the same pair (one male, one female)
    DeathEvent male_vampire_death{.enemy_id = 20,
                                  .type = EnemyType::MALE_VAMPIRE,
                                  .room_level = 2,
                                  .spawn_group_id = 77,
                                  .player_id = 2,
                                  .drops = {}};
    DeathEvent female_vampire_death{.enemy_id = 21,
                                    .type = EnemyType::FEMALE_VAMPIRE,
                                    .room_level = 2,
                                    .spawn_group_id = 77,
                                    .player_id = 2,
                                    .drops = {}};
    center.register_enemy_kill(male_vampire_death, context);
    center.register_enemy_kill(female_vampire_death, context);
    EXPECT_TRUE(combat_bundle->has_vampires_completed());

    // 3 skeletons in consecutive rooms
    for (uint8_t room_lvl = 1; room_lvl <= 3; ++room_lvl) {
        DeathEvent skeleton_death{.enemy_id = static_cast<uint32_t>(30 + room_lvl),
                                  .type = EnemyType::SKELETON,
                                  .room_level = room_lvl,
                                  .spawn_group_id = static_cast<uint32_t>(100 + room_lvl),
                                  .player_id = 3,
                                  .drops = {}};
        center.register_enemy_kill(skeleton_death, context);
    }
    EXPECT_TRUE(combat_bundle->has_skeletons_completed());

    EXPECT_FALSE(combat_bundle->is_completed());

    // Skull survived
    center.register_skull_survived(1, context);
    EXPECT_TRUE(combat_bundle->has_skull_completed());
    EXPECT_TRUE(combat_bundle->is_completed());
}

TEST_F(CommunityCenterTest, WorldCombatActionAdvancesCombatBundle) {
    World world = make_world_with_players();
    CommunityCenter& center = world.get_town().get_community_center();
    CombatBundle* combat_bundle =
            dynamic_cast<CombatBundle*>(center.find_bundle(BundleType::COMBAT));
    ASSERT_NE(combat_bundle, nullptr);

    Zone* dungeon_zone = nullptr;
    const std::vector<Room>& rooms = world.get_dungeon().get_rooms();
    for (std::size_t index = 0; index < rooms.size(); ++index) {
        dungeon_zone = world.get_map().find_zone(rooms[index].get_zone_id());
        if (dungeon_zone != nullptr) {
            break;
        }
    }
    ASSERT_NE(dungeon_zone, nullptr);

    Room* room = world.get_dungeon().find_room(dungeon_zone->id());
    ASSERT_NE(room, nullptr);

    const TilePos spawn_tile{5, 5};
    Enemy* placed = room->place_enemy(*dungeon_zone, EnemyType::ORC, spawn_tile);
    ASSERT_NE(placed, nullptr);

    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->set_zone_id(dungeon_zone->id());
    player->set_position(
            Position{static_cast<float>(spawn_tile.x), static_cast<float>(spawn_tile.y)});

    while (placed->is_alive()) {
        world.apply_action(1, Action{.type = ActionType::SELECT_SLOT,
                                     .target_x = 0.0f,
                                     .target_y = 0.0f,
                                     .target_entity_id = 0,
                                     .item_slot = 3});
        world.apply_action(1, Action{.type = ActionType::USE_TOOL,
                                     .target_x = static_cast<float>(spawn_tile.x) + 0.5f,
                                     .target_y = static_cast<float>(spawn_tile.y) + 0.5f,
                                     .target_entity_id = 0,
                                     .item_slot = 0});
        world.update(0.35f);
    }

    EXPECT_FALSE(combat_bundle->has_orcs_completed());
}
