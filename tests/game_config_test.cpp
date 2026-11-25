#include <filesystem>
#include <fstream>
#include <string>

#include <gtest/gtest.h>

#include "config/game_config_parser.h"
#include "game/town/merchant/clint.h"
#include "game/town/merchant/marnie.h"
#include "game/world.h"
#include "map/map_parser.h"

#include "default_map_zones.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "assets/maps"
#endif

#ifndef TEST_CONFIG_DIR
#define TEST_CONFIG_DIR "assets/config"
#endif

TEST(GameConfigParserTest, EmptyTomlKeepsDefaults) {
    const GameConfigParser parser;
    const GameConfig config = parser.parse("");

    EXPECT_EQ(config.time.day_speed, DaySpeed::MEDIUM);
    EXPECT_EQ(config.player.life, 100u);
    EXPECT_EQ(config.player.energy, 100u);
    EXPECT_EQ(config.player.sword_damage, 4u);

    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).life, 20u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).damage, 5u);
    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).life, 40u);
    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).damage, 10u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).life, 70u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).damage, 22u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).life, 70u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).damage, 15u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKULL).damage, 8u);

    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY_SEED).buy, 10u);
    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY).sell, 25u);
    EXPECT_EQ(config.economy.prices.at(ItemType::COAL).sell, 10u);
    EXPECT_EQ(config.economy.prices.at(ItemType::CHEST).buy, 50u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).buy, 80u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).sell, 20u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).buy, 20u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).sell, 5u);
}

TEST(GameConfigParserTest, ParsesFullConfiguration) {
    const std::string toml_text = R"(
[time]
day_speed = "fast"

[player]
life = 150
energy = 120
sword_damage = 12

[enemies.skeleton]
life = 30
damage = 7

[enemies.orc]
life = 60
damage = 14

[enemies.male_vampire]
life = 90
damage = 28

[enemies.female_vampire]
life = 85
damage = 19

[enemies.skull]
life = 5
damage = 11

[prices.strawberry_seed]
buy = 15

[prices.strawberry]
sell = 40

[prices.coal]
sell = 18

[prices.furniture_statue]
buy = 120

[animals.cow]
buy = 100
sell = 25

[animals.hen]
buy = 30
sell = 7
)";

    const GameConfigParser parser;
    const GameConfig config = parser.parse(toml_text);

    EXPECT_EQ(config.time.day_speed, DaySpeed::FAST);
    EXPECT_EQ(config.player.life, 150u);
    EXPECT_EQ(config.player.energy, 120u);
    EXPECT_EQ(config.player.sword_damage, 12u);

    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).life, 30u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).damage, 7u);
    EXPECT_FLOAT_EQ(config.combat.for_type(EnemyType::SKELETON).speed, 2.0f);

    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).life, 60u);
    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).damage, 14u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).life, 90u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).damage, 28u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).life, 85u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).damage, 19u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKULL).life, 5u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKULL).damage, 11u);

    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY_SEED).buy, 15u);
    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY).sell, 40u);
    EXPECT_EQ(config.economy.prices.at(ItemType::COAL).sell, 18u);
    EXPECT_EQ(config.economy.prices.at(ItemType::FURNITURE_STATUE).buy, 120u);
    // Un precio no mencionado conserva su default.
    EXPECT_EQ(config.economy.prices.at(ItemType::GOLD).sell, 80u);

    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).buy, 100u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).sell, 25u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).buy, 30u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).sell, 7u);
}

// Los nombres del .toml van en ingles y con un solo nombre por cosa: asi dos
// claves nunca configuran lo mismo.
TEST(GameConfigParserTest, AcceptsOnlyTheEnglishNames) {
    const GameConfigParser parser;

    EXPECT_EQ(parser.parse("[time]\nday_speed = \"slow\"\n").time.day_speed, DaySpeed::SLOW);
    EXPECT_EQ(parser.parse("[time]\nday_speed = \"medium\"\n").time.day_speed, DaySpeed::MEDIUM);
    EXPECT_EQ(parser.parse("[time]\nday_speed = \"fast\"\n").time.day_speed, DaySpeed::FAST);

    EXPECT_THROW(parser.parse("[time]\nday_speed = \"lento\"\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[time]\nday_speed = \"Slow\"\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[time]\nday_speed = \"FAST\"\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[animals.vaca]\nbuy = 95\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[animals.gallina]\nsell = 6\n"), GameConfigParseError);
}

TEST(GameConfigParserTest, RejectsInvalidValuesAndUnknownKeys) {
    const GameConfigParser parser;

    EXPECT_THROW(parser.parse("[time]\nday_speed = \"turbo\"\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[player]\nlife = 0\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[player]\nenergy = -5\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[player]\nsword_damage = 70000\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[enemies.dragon]\nlife = 100\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[enemies.orc]\ndamage = 0\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[prices.diamond]\nsell = 100\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[prices.coal]\nsell = -1\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[animals.sheep]\nbuy = 50\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[session]\nmax_players = 4\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("invalid = [toml"), GameConfigParseError);
}

TEST(GameConfigParserTest, RejectsValuesThatAreNotExactIntegers) {
    const GameConfigParser parser;

    EXPECT_THROW(parser.parse("[player]\nlife = true\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[player]\nlife = 5.0\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[enemies.orc]\ndamage = 2.5\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[prices.coal]\nsell = false\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[prices.coal]\nsell = \"10\"\n"), GameConfigParseError);
}

TEST(GameConfigParserTest, RejectsPricesAboveTheCap) {
    const GameConfigParser parser;

    EXPECT_EQ(parser.parse("[prices.coal]\nsell = 100000\n").economy.prices.at(ItemType::COAL).sell,
              100000u);
    EXPECT_THROW(parser.parse("[prices.coal]\nsell = 100001\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[prices.coal]\nsell = 4294967295\n"), GameConfigParseError);
    EXPECT_THROW(parser.parse("[animals.cow]\nbuy = 4000000000\n"), GameConfigParseError);
}

TEST(GameConfigParserTest, LoadsFromFileAndThrowsIfMissing) {
    const GameConfigParser parser;
    const std::filesystem::path temp_path =
            std::filesystem::temp_directory_path() / "stardew_game_config_test.toml";

    {
        std::ofstream out(temp_path);
        out << "[time]\nday_speed = \"slow\"\n[player]\nlife = 200\n";
    }

    const GameConfig config = parser.load(temp_path.string());
    EXPECT_EQ(config.time.day_speed, DaySpeed::SLOW);
    EXPECT_EQ(config.player.life, 200u);

    std::filesystem::remove(temp_path);
    EXPECT_THROW(parser.load(temp_path.string()), GameConfigParseError);
}

TEST(GameConfigParserTest, LoadsDefaultConfigFileFromAssets) {
    const GameConfigParser parser;
    const GameConfig config = parser.load(std::string(TEST_CONFIG_DIR) + "/default_config.toml");

    EXPECT_EQ(config.time.day_speed, DaySpeed::MEDIUM);
    EXPECT_EQ(config.player.life, 100u);
    EXPECT_EQ(config.player.energy, 100u);
    EXPECT_EQ(config.player.sword_damage, 4u);

    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).life, 20u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKELETON).damage, 5u);
    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).life, 40u);
    EXPECT_EQ(config.combat.for_type(EnemyType::ORC).damage, 10u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).life, 70u);
    EXPECT_EQ(config.combat.for_type(EnemyType::MALE_VAMPIRE).damage, 22u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).life, 70u);
    EXPECT_EQ(config.combat.for_type(EnemyType::FEMALE_VAMPIRE).damage, 15u);
    EXPECT_EQ(config.combat.for_type(EnemyType::SKULL).damage, 8u);

    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY_SEED).buy, 10u);
    EXPECT_EQ(config.economy.prices.at(ItemType::STRAWBERRY).sell, 25u);
    EXPECT_EQ(config.economy.prices.at(ItemType::COAL).sell, 10u);
    EXPECT_EQ(config.economy.prices.at(ItemType::CHEST).buy, 50u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).buy, 80u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::COW).sell, 20u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).buy, 20u);
    EXPECT_EQ(config.economy.animal_prices.at(AnimalType::HEN).sell, 5u);
}

TEST(GameConfigWiringTest, ClintAndMarnieUseConfiguredEconomyPrices) {
    const GameConfigParser parser;
    const GameConfig config = parser.parse(R"(
[prices.coal]
sell = 25

[prices.gold]
sell = 150

[animals.cow]
buy = 110
sell = 35

[animals.hen]
buy = 30
sell = 9
)");

    Player player(1, "tester", PlayerAppearance{}, 0, Position(1.0f, 1.0f));
    player.add_item(ItemType::COAL, 2);
    player.add_item(ItemType::GOLD, 1);

    Clint clint(config.economy);
    EXPECT_NE(clint.handle_command(player, "/consultar_catalogo", "").find("25 de oro"),
              std::string::npos);
    EXPECT_NE(clint.handle_command(player, "/vender", "carbon 2").find("50 de oro"),
              std::string::npos);
    EXPECT_NE(clint.handle_command(player, "/vender", "oro 1").find("150 de oro"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 200u);

    Farm farm;
    Town town(config.economy, farm);
    town.rebind_farm(farm);
    Merchant* marnie = town.find_merchant("marnie");
    ASSERT_NE(marnie, nullptr);

    EXPECT_NE(marnie->handle_command(player, "/comprar", "vaca 1").find("110 de oro"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 90u);
    EXPECT_NE(marnie->handle_command(player, "/vender", "vaca 1").find("35 de oro"),
              std::string::npos);
    EXPECT_EQ(player.get_gold(), 125u);
}

TEST(GameConfigWiringTest, WorldWiresConfigToClockPlayerDungeonAndMerchants) {
    const GameConfigParser parser;
    const GameConfig config = parser.parse(R"(
[time]
day_speed = "fast"

[player]
life = 180
energy = 140
sword_damage = 25

[enemies.skeleton]
life = 50
damage = 13

[enemies.orc]
life = 75
damage = 17

[prices.strawberry_seed]
buy = 33

[prices.chest]
buy = 77

[prices.silver]
sell = 99

[animals.hen]
buy = 42
sell = 11
)");

    MapParser map_parser;
    Map map = map_parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
    GameEventLog event_log;
    World world(std::move(map), event_log, config);

    ASSERT_TRUE(world.add_player(1, "hero"));
    Player* hero = world.player(1);
    ASSERT_NE(hero, nullptr);
    EXPECT_EQ(hero->get_max_health(), 180u);
    EXPECT_EQ(hero->get_health(), 180u);
    EXPECT_EQ(hero->get_max_energy(), 140u);
    EXPECT_EQ(hero->get_energy(), 140u);

    // En FAST el dia dura 480 s reales (6 s por paso de 15 min); en MEDIUM serian 10.5 s por paso.
    // Avanzando 7 s en ticks chicos, FAST ya avanzo un paso y MEDIUM todavia no.
    const uint16_t start_minutes = world.game_time_minutes();
    for (int i = 0; i < 70; ++i) {
        world.update(0.1f);
    }
    EXPECT_GT(world.game_time_minutes(), start_minutes);

    // En nivel 1 de mazmorra solo spawnean esqueletos o calaveras; probamos golpear un esqueleto
    // colocando uno en la sala para verificar life=50 y damage=13 del CombatConfig cableado.
    Room* level1 = world.get_dungeon().find_room(default_map::ZONE_DUNGEON_LEVEL_1);
    const Zone* level1_zone = world.get_map().find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(level1, nullptr);
    ASSERT_NE(level1_zone, nullptr);
    Enemy* skeleton = level1->place_enemy(*level1_zone, EnemyType::SKELETON, TilePos{5, 5});
    ASSERT_NE(skeleton, nullptr);
    EXPECT_EQ(skeleton->get_damage(), 13u);

    hero->set_zone_id(default_map::ZONE_DUNGEON_LEVEL_1);
    hero->set_position(Position(5.5f, 6.5f));
    EXPECT_TRUE(level1->hit_enemy(*hero, TilePos{5, 5}, 0).hit_occurred);
    // Con life=50 y sword_damage=25 queda al 50% en el primer golpe y muere en el segundo.
    EXPECT_TRUE(skeleton->is_alive());
    EXPECT_EQ(skeleton->health_percent(), 50u);
    EXPECT_TRUE(level1->hit_enemy(*hero, TilePos{5, 5}, 0).hit_occurred);
    EXPECT_FALSE(skeleton->is_alive());

    // Verificar los 4 comerciantes en Town usando los precios configurados.
    hero->add_gold(1000);
    hero->add_item(ItemType::SILVER, 1);

    Merchant* pierre = world.find_merchant("pierre");
    Merchant* robin = world.find_merchant("robin");
    Merchant* clint = world.find_merchant("clint");
    Merchant* marnie = world.find_merchant("marnie");
    ASSERT_NE(pierre, nullptr);
    ASSERT_NE(robin, nullptr);
    ASSERT_NE(clint, nullptr);
    ASSERT_NE(marnie, nullptr);

    EXPECT_NE(pierre->handle_command(*hero, "/comprar", "frutilla 1").find("33 de oro"),
              std::string::npos);
    EXPECT_NE(clint->handle_command(*hero, "/vender", "plata 1").find("99 de oro"),
              std::string::npos);
    EXPECT_NE(robin->handle_command(*hero, "/comprar", "cofre 1").find("77 de oro"),
              std::string::npos);
    EXPECT_NE(marnie->handle_command(*hero, "/comprar", "gallina 1").find("42 de oro"),
              std::string::npos);
    EXPECT_NE(marnie->handle_command(*hero, "/vender", "gallina 1").find("11 de oro"),
              std::string::npos);
}
