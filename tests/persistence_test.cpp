#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "game/town/bundle.h"
#include "game/town/community_center.h"
#include "game/world.h"
#include "map/map_parser.h"
#include "persistence/match_persistence_manager.h"
#include "persistence/save_serializer.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

namespace {

class PersistenceIntegrationTest: public ::testing::Test {
protected:
    // Vive mas que cada World del test: World guarda una referencia.
    GameEventLog event_log;
    MapParser parser;

    Map load_default_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

    std::string robin_catalog(World& world) {
        return world.get_town().find_merchant("robin")->handle_command(*world.player(1),
                                                                       "/consultar_catalogo", "");
    }
};

}  // namespace

TEST(SaveSerializerTest, RoundTripPreservesSaveData) {
    GameSave save;
    save.game_name = "PelicanFarm";
    save.invite_code = "K8X2P9";
    save.map_id = "default";
    save.owner_username = "FarmerJohn";
    save.owner_name = "FarmerJohn";
    save.owner_appearance = PlayerAppearance{.hat = 1, .hair = 2, .shirt = 3, .pants = 4};
    save.multiplayer = true;

    PlayerSave player;
    player.username = "FarmerJohn";
    player.name = "FarmerJohn";
    player.appearance = PlayerAppearance{.hat = 5, .hair = 6, .shirt = 7, .pants = 8};
    player.pos_x = 10.5f;
    player.pos_y = 20.25f;
    player.zone_id = 3;
    player.facing = Direction::LEFT;
    player.health_current = 90;
    player.health_max = 100;
    player.energy_current = 40;
    player.energy_max = 120;
    player.gold = 500;
    player.equipped_slot = 2;
    player.bed_slot = 2;
    player.inventory.push_back(InventorySlot{ItemType::GOLD, 7, 3});
    save.players.push_back(player);

    FarmTileSave tile;
    tile.tile_x = 4;
    tile.tile_y = 5;
    tile.waterings_today = 2;
    tile.crop = CropType::STRAWBERRY;
    tile.days_growing = 2;
    tile.late_waterings = 3;
    tile.days_ready = 1;
    save.farm_tiles.push_back(tile);

    AnimalSave animal;
    animal.type = AnimalType::COW;
    animal.days_since_product = 1;
    animal.pos_x = 10.5f;
    animal.pos_y = 6.25f;
    animal.zone_id = 2;
    save.animals.push_back(animal);

    SaveSerializer serializer;
    GameSave restored = serializer.deserialize(serializer.serialize(save));

    EXPECT_EQ(restored.game_name, save.game_name);
    EXPECT_EQ(restored.invite_code, save.invite_code);
    EXPECT_EQ(restored.map_id, save.map_id);
    EXPECT_EQ(restored.owner_username, save.owner_username);
    EXPECT_EQ(restored.owner_name, save.owner_name);
    EXPECT_EQ(restored.owner_appearance.hat, save.owner_appearance.hat);
    EXPECT_EQ(restored.multiplayer, save.multiplayer);

    ASSERT_EQ(restored.players.size(), 1u);
    const PlayerSave& restored_player = restored.players[0];
    EXPECT_EQ(restored_player.username, player.username);
    EXPECT_EQ(restored_player.name, player.name);
    EXPECT_FLOAT_EQ(restored_player.pos_x, player.pos_x);
    EXPECT_FLOAT_EQ(restored_player.pos_y, player.pos_y);
    EXPECT_EQ(restored_player.zone_id, player.zone_id);
    EXPECT_EQ(restored_player.facing, player.facing);
    EXPECT_EQ(restored_player.health_current, player.health_current);
    EXPECT_EQ(restored_player.energy_current, player.energy_current);
    EXPECT_EQ(restored_player.gold, player.gold);
    EXPECT_EQ(restored_player.equipped_slot, player.equipped_slot);
    EXPECT_EQ(restored_player.bed_slot, player.bed_slot);

    ASSERT_EQ(restored_player.inventory.size(), 1u);
    EXPECT_EQ(restored_player.inventory[0].type, player.inventory[0].type);
    EXPECT_EQ(restored_player.inventory[0].quantity, player.inventory[0].quantity);
    EXPECT_EQ(restored_player.inventory[0].quality, player.inventory[0].quality);

    ASSERT_EQ(restored.farm_tiles.size(), 1u);
    EXPECT_EQ(restored.farm_tiles[0].tile_x, tile.tile_x);
    EXPECT_EQ(restored.farm_tiles[0].tile_y, tile.tile_y);
    EXPECT_EQ(restored.farm_tiles[0].waterings_today, tile.waterings_today);
    EXPECT_EQ(restored.farm_tiles[0].crop, tile.crop);
    EXPECT_EQ(restored.farm_tiles[0].days_growing, tile.days_growing);
    EXPECT_EQ(restored.farm_tiles[0].late_waterings, tile.late_waterings);
    EXPECT_EQ(restored.farm_tiles[0].days_ready, tile.days_ready);

    ASSERT_EQ(restored.animals.size(), 1u);
    EXPECT_EQ(restored.animals[0].type, animal.type);
    EXPECT_EQ(restored.animals[0].days_since_product, animal.days_since_product);
    EXPECT_FLOAT_EQ(restored.animals[0].pos_x, animal.pos_x);
    EXPECT_FLOAT_EQ(restored.animals[0].pos_y, animal.pos_y);
    EXPECT_EQ(restored.animals[0].zone_id, animal.zone_id);
    EXPECT_EQ(restored.farm_tiles[0].days_growing, tile.days_growing);
}

TEST(SaveSerializerTest, PreservesGoldGreaterThanSignedInt32) {
    GameSave save;
    save.game_name = "RichFarm";
    save.map_id = "default";
    save.owner_name = "Scrooge";

    PlayerSave player;
    player.name = "Scrooge";
    player.gold = 3000000000u;  // > 2.147.483.647
    save.players.push_back(player);

    SaveSerializer serializer;
    std::string toml_str = serializer.serialize(save);
    GameSave restored = serializer.deserialize(toml_str);

    ASSERT_EQ(restored.players.size(), 1u);
    EXPECT_EQ(restored.players[0].gold, 3000000000u);
}

TEST(SaveSerializerTest, ValidatesCorruptEnumsAndNumbers) {
    std::string corrupt_toml = R"(
version = 1
game_name = "Test"
invite_code = "ABC123"
map_id = "default"
owner_username = "Tester"
owner_name = "Tester"
multiplayer = false
current_day = 1
robin_page = 0
market_bonus_active = false
market_bonus_pending = false
chests = []
furniture = []
bundles = []

[owner_appearance]
hat = 0
hair = 0
shirt = 0
pants = 0

[[players]]
username = "Tester"
name = "Tester"
pos_x = 0.0
pos_y = 0.0
zone_id = 999999
facing = 42
health_current = 500000
health_max = 500000
energy_current = 500000
energy_max = 500000
gold = 500000000000000
equipped_slot = 999
bed_slot = -1

[players.appearance]
hat = 0
hair = 0
shirt = 0
pants = 0

[[players.inventory]]
type = 250
quantity = 9999
quality = 999

[[farm_tiles]]
tile_x = 70000
tile_y = 70000
waterings_today = 400
crop = 123
days_growing = 500
late_waterings = 400
days_ready = 400

[[animals]]
type = 250
days_since_product = 999
pos_x = 0.0
pos_y = 0.0
zone_id = 0
)";

    SaveSerializer serializer;
    GameSave restored = serializer.deserialize(corrupt_toml);

    ASSERT_EQ(restored.players.size(), 1u);
    const auto& p = restored.players[0];
    EXPECT_EQ(p.zone_id, 0);               // uint16 default
    EXPECT_EQ(p.facing, Direction::DOWN);  // enum fallback
    EXPECT_EQ(p.gold, UINT32_MAX);         // clamped to UINT32_MAX
    EXPECT_EQ(p.equipped_slot, 0);         // uint8 fallback

    ASSERT_EQ(p.inventory.size(), 1u);
    EXPECT_EQ(p.inventory[0].type, ItemType::NONE);  // enum fallback
    EXPECT_EQ(p.inventory[0].quantity, 0);           // uint8 fallback
    EXPECT_EQ(p.inventory[0].quality, 0);

    ASSERT_EQ(restored.farm_tiles.size(), 1u);
    EXPECT_EQ(restored.farm_tiles[0].crop, CropType::NONE);  // enum fallback
    EXPECT_EQ(restored.farm_tiles[0].days_growing, 0);       // uint8 fallback

    EXPECT_TRUE(restored.animals.empty());              // tipo invalido: se descarta
    EXPECT_EQ(restored.farm_tiles[0].days_growing, 0);  // uint8 fallback
    EXPECT_EQ(restored.farm_tiles[0].waterings_today, 0);
}

TEST(SaveSerializerTest, RoundTripPreservesChestsSlotBySlot) {
    GameSave save;
    save.game_name = "ConCofre";
    save.map_id = "default";
    save.owner_name = "Farmer";

    ChestSave chest;
    chest.zone_id = 1;
    chest.tile_x = 4;
    chest.tile_y = 2;
    chest.object_id = 17;
    chest.slots.resize(30);
    chest.slots[3] = InventorySlot{ItemType::EGG, 50, 0};
    chest.slots[7] = InventorySlot{ItemType::GOLD, 12, 3};
    save.chests.push_back(chest);

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    ASSERT_EQ(restored.chests.size(), 1u);
    const ChestSave& back = restored.chests[0];
    EXPECT_EQ(back.zone_id, 1);
    EXPECT_EQ(back.tile_x, 4);
    EXPECT_EQ(back.tile_y, 2);
    EXPECT_EQ(back.object_id, 17u);
    ASSERT_EQ(back.slots.size(), 30u);
    EXPECT_EQ(back.slots[3].type, ItemType::EGG);
    EXPECT_EQ(back.slots[3].quantity, 50);
    EXPECT_EQ(back.slots[7].type, ItemType::GOLD);
    EXPECT_EQ(back.slots[7].quantity, 12);
    EXPECT_EQ(back.slots[7].quality, 3);
    // Los huecos del medio siguen siendo huecos: cada item vuelve a su slot.
    EXPECT_EQ(back.slots[5].type, ItemType::NONE);
}

TEST(SaveSerializerTest, AChestInThePlayerInventorySurvivesTheSave) {
    GameSave save;
    save.game_name = "CofreSinColocar";
    save.map_id = "default";
    save.owner_name = "Farmer";

    PlayerSave player;
    player.name = "Farmer";
    player.inventory.push_back(InventorySlot{ItemType::CHEST, 1, 0});
    save.players.push_back(player);

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    ASSERT_EQ(restored.players.size(), 1u);
    ASSERT_EQ(restored.players[0].inventory.size(), 1u);
    EXPECT_EQ(restored.players[0].inventory[0].type, ItemType::CHEST);
    EXPECT_EQ(restored.players[0].inventory[0].quantity, 1);
}

TEST(SaveSerializerTest, RoundTripPreservesFurniture) {
    GameSave save;
    save.game_name = "ConMuebles";
    save.map_id = "default";
    save.owner_name = "Farmer";

    save.furniture.push_back(FurnitureSave{.zone_id = 1,
                                           .tile_x = 3,
                                           .tile_y = 4,
                                           .type = ItemType::FURNITURE_TABLE,
                                           .object_id = 23});
    save.furniture.push_back(FurnitureSave{.zone_id = 0,
                                           .tile_x = 7,
                                           .tile_y = 2,
                                           .type = ItemType::FURNITURE_STATUE,
                                           .object_id = 24});

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    ASSERT_EQ(restored.furniture.size(), 2u);
    EXPECT_EQ(restored.furniture[0].zone_id, 1);
    EXPECT_EQ(restored.furniture[0].tile_x, 3);
    EXPECT_EQ(restored.furniture[0].tile_y, 4);
    EXPECT_EQ(restored.furniture[0].type, ItemType::FURNITURE_TABLE);
    EXPECT_EQ(restored.furniture[0].object_id, 23u);
    EXPECT_EQ(restored.furniture[1].zone_id, 0);
    EXPECT_EQ(restored.furniture[1].tile_x, 7);
    EXPECT_EQ(restored.furniture[1].tile_y, 2);
    EXPECT_EQ(restored.furniture[1].type, ItemType::FURNITURE_STATUE);
    EXPECT_EQ(restored.furniture[1].object_id, 24u);
}

TEST(SaveSerializerTest, RoundTripPreservesDayRobinPageAndMarketBonus) {
    GameSave save;
    save.current_day = 7;
    save.robin_page = 1;
    save.market_bonus_active = true;
    save.market_bonus_pending = true;

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    EXPECT_EQ(restored.current_day, 7);
    EXPECT_EQ(restored.robin_page, 1);
    EXPECT_TRUE(restored.market_bonus_active);
    EXPECT_TRUE(restored.market_bonus_pending);
}

TEST(SaveSerializerTest, RejectsSaveMissingARequiredKey) {
    GameSave save;
    save.game_name = "SinDia";
    SaveSerializer serializer;
    std::string toml_str = serializer.serialize(save);

    // Un save que no tiene todas las claves que serialize escribe se descarta.
    const std::string without_day = R"(
version = 1
game_name = "SinDia"
invite_code = ""
map_id = ""
owner_username = ""
owner_name = ""
multiplayer = false
robin_page = 0
market_bonus_active = false
market_bonus_pending = false
players = []
farm_tiles = []
animals = []
chests = []
furniture = []
bundles = []

[owner_appearance]
hat = 0
hair = 0
shirt = 0
pants = 0
)";

    EXPECT_THROW(serializer.deserialize(without_day), std::runtime_error);
    EXPECT_EQ(serializer.deserialize(toml_str).current_day, 1u);
}

TEST_F(PersistenceIntegrationTest, DayAndRobinPageSurviveRestart) {
    World original(load_default_map(), event_log);
    original.add_player(1, "Ana");
    const std::string catalog_day_one = robin_catalog(original);

    original.advance_day();
    ASSERT_EQ(original.current_day(), 2u);
    const std::string catalog_day_two = robin_catalog(original);
    ASSERT_NE(catalog_day_one, catalog_day_two);
    EXPECT_NE(catalog_day_two.find("florero"), std::string::npos);

    MatchPersistenceManager manager(nullptr);
    const GameSave save = manager.build_save(GameSave{}, original, {}, "partida");
    SaveSerializer serializer;
    const GameSave restored_metadata = serializer.deserialize(serializer.serialize(save));

    World restored(load_default_map(), event_log);
    restored.add_player(1, "Ana");
    restored.restore_day(restored_metadata.current_day);
    restored.restore_robin_page(restored_metadata.robin_page);

    EXPECT_EQ(restored.current_day(), 2u);
    EXPECT_EQ(robin_catalog(restored), catalog_day_two);
}

TEST_F(PersistenceIntegrationTest, MarketBonusSurvivesRestartAndExpiresNextDay) {
    World original(load_default_map(), event_log);
    original.add_player(1, "Ana");
    CommunityRewardContext context = original.create_reward_context();
    original.get_town().get_community_center().donate_gold(10000, context);
    ASSERT_FALSE(original.get_town().is_market_bonus_active());
    original.advance_day();
    ASSERT_TRUE(original.get_town().is_market_bonus_active());

    MatchPersistenceManager manager(nullptr);
    const GameSave save = manager.build_save(GameSave{}, original, {}, "partida");
    SaveSerializer serializer;
    const GameSave restored_metadata = serializer.deserialize(serializer.serialize(save));

    World restored(load_default_map(), event_log);
    restored.add_player(1, "Ana");
    restored.restore_day(restored_metadata.current_day);
    restored.restore_robin_page(restored_metadata.robin_page);
    restored.restore_market_bonus_state(restored_metadata.market_bonus_active,
                                        restored_metadata.market_bonus_pending);

    ASSERT_TRUE(restored.get_town().is_market_bonus_active());
    Player* player = restored.player(1);
    ASSERT_NE(player, nullptr);
    Merchant* clint = restored.get_town().find_merchant("clint");
    ASSERT_NE(clint, nullptr);
    ASSERT_EQ(player->add_item(ItemType::COAL, 1), 0u);
    EXPECT_NE(clint->handle_command(*player, "/vender", "carbon 1").find("20 de oro"),
              std::string::npos);

    restored.advance_day();
    EXPECT_FALSE(restored.get_town().is_market_bonus_active());
    ASSERT_EQ(player->add_item(ItemType::COAL, 1), 0u);
    EXPECT_NE(clint->handle_command(*player, "/vender", "carbon 1").find("10 de oro"),
              std::string::npos);
}

TEST(SaveSerializerTest, RoundTripPreservesSeedsProductsAndFurnitureInInventory) {
    GameSave save;
    save.game_name = "InventarioVariado";
    save.map_id = "default";
    save.owner_name = "Farmer";

    PlayerSave player;
    player.name = "Farmer";
    player.inventory = {
            InventorySlot{ItemType::STRAWBERRY_SEED, 5, 0},
            InventorySlot{ItemType::PUMPKIN, 3, 2},
            InventorySlot{ItemType::FURNITURE_LAMP, 1, 0},
    };
    save.players.push_back(player);

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    ASSERT_EQ(restored.players.size(), 1u);
    ASSERT_EQ(restored.players[0].inventory.size(), 3u);
    EXPECT_EQ(restored.players[0].inventory[0].type, ItemType::STRAWBERRY_SEED);
    EXPECT_EQ(restored.players[0].inventory[1].type, ItemType::PUMPKIN);
    EXPECT_EQ(restored.players[0].inventory[1].quality, 2);
    EXPECT_EQ(restored.players[0].inventory[2].type, ItemType::FURNITURE_LAMP);
}

TEST(SaveSerializerTest, RoundTripPreservesBundleProgress) {
    GameSave save;
    save.game_name = "Bundles";

    BundleSave crops;
    crops.type = BundleType::CROPS;
    crops.requirements.push_back(BundleRequirementSave{ItemType::STRAWBERRY, 2});
    save.bundles.push_back(crops);

    BundleSave money;
    money.type = BundleType::MONEY;
    money.donated_gold = 4000;
    save.bundles.push_back(money);

    BundleSave combat;
    combat.type = BundleType::COMBAT;
    combat.skeletons_completed = true;
    combat.skull_completed = true;
    save.bundles.push_back(combat);

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));

    ASSERT_EQ(restored.bundles.size(), 3u);

    EXPECT_EQ(restored.bundles[0].type, BundleType::CROPS);
    ASSERT_EQ(restored.bundles[0].requirements.size(), 1u);
    EXPECT_EQ(restored.bundles[0].requirements[0].item_type, ItemType::STRAWBERRY);
    EXPECT_EQ(restored.bundles[0].requirements[0].donated, 2u);

    EXPECT_EQ(restored.bundles[1].type, BundleType::MONEY);
    EXPECT_EQ(restored.bundles[1].donated_gold, 4000u);

    EXPECT_EQ(restored.bundles[2].type, BundleType::COMBAT);
    EXPECT_TRUE(restored.bundles[2].skeletons_completed);
    EXPECT_FALSE(restored.bundles[2].vampires_completed);
    EXPECT_TRUE(restored.bundles[2].skull_completed);
}

TEST(SaveSerializerTest, RejectsSaveMissingBundles) {
    GameSave save;
    save.game_name = "SinBundles";
    SaveSerializer serializer;

    std::string toml_str = serializer.serialize(save);
    const std::string key = "bundles = []";
    const std::size_t position = toml_str.find(key);
    ASSERT_NE(position, std::string::npos) << toml_str;
    toml_str.erase(position, key.size());

    EXPECT_THROW(serializer.deserialize(toml_str), std::runtime_error);
}

TEST_F(PersistenceIntegrationTest, CommunityCenterProgressSurvivesRestart) {
    World original(load_default_map(), event_log);
    original.add_player(1, "Ana");
    CommunityCenter& center = original.get_town().get_community_center();
    CommunityRewardContext context = original.create_reward_context();

    ASSERT_TRUE(center.donate_item(BundleType::CROPS, ItemType::STRAWBERRY, 2, Quality::AMAZING,
                                   context));
    ASSERT_TRUE(center.donate_gold(4000, context));

    MatchPersistenceManager manager(nullptr);
    const GameSave save = manager.build_save(GameSave{}, original, {}, "partida");
    SaveSerializer serializer;
    const GameSave restored_metadata = serializer.deserialize(serializer.serialize(save));

    World restored(load_default_map(), event_log);
    restored.restore_bundles(restored_metadata.bundles);

    CommunityCenter& restored_center = restored.get_town().get_community_center();

    auto* crops = dynamic_cast<ItemBundle*>(restored_center.find_bundle(BundleType::CROPS));
    ASSERT_NE(crops, nullptr);
    EXPECT_EQ(crops->get_requirements().at(ItemType::STRAWBERRY).donated_quantity, 2u);
    EXPECT_FALSE(crops->is_completed());

    auto* money = dynamic_cast<MoneyBundle*>(restored_center.find_bundle(BundleType::MONEY));
    ASSERT_NE(money, nullptr);
    EXPECT_EQ(money->get_donated_gold(), 4000u);
    EXPECT_FALSE(money->is_completed());
}

TEST_F(PersistenceIntegrationTest, RestoringBundlesDoesNotReapplyRewards) {
    World original(load_default_map(), event_log);
    original.add_player(1, "Ana");
    CommunityCenter& center = original.get_town().get_community_center();
    CommunityRewardContext context = original.create_reward_context();
    ASSERT_TRUE(center.donate_gold(10000, context));

    auto* original_money = dynamic_cast<MoneyBundle*>(center.find_bundle(BundleType::MONEY));
    ASSERT_NE(original_money, nullptr);
    ASSERT_TRUE(original_money->is_completed());
    ASSERT_TRUE(original_money->is_reward_applied());

    MatchPersistenceManager manager(nullptr);
    const GameSave save = manager.build_save(GameSave{}, original, {}, "partida");
    SaveSerializer serializer;
    const GameSave restored_metadata = serializer.deserialize(serializer.serialize(save));

    World restored(load_default_map(), event_log);
    restored.restore_bundles(restored_metadata.bundles);

    auto* money = dynamic_cast<MoneyBundle*>(
            restored.get_town().get_community_center().find_bundle(BundleType::MONEY));
    ASSERT_NE(money, nullptr);
    EXPECT_TRUE(money->is_completed());
    EXPECT_TRUE(money->is_reward_applied());
    EXPECT_FALSE(restored.get_town().is_market_bonus_pending());
}
