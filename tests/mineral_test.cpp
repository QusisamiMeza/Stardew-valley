#include <random>

#include <gtest/gtest.h>

#include "game/dungeon/mineral_catalog.h"
#include "game/dungeon/mineral_rock.h"

TEST(MineralTest, CatalogMatchesEnunciadoSpecs) {
    MineralCatalog catalog;

    // Carbón: común, poco tiempo (1 hit), precio 10
    const auto coal = catalog.get_data(ItemType::COAL);
    ASSERT_TRUE(coal.has_value());
    EXPECT_EQ(coal->hits_required, 1);
    EXPECT_EQ(coal->sell_price, 10u);
    EXPECT_EQ(coal->min_room_level, 1);
    EXPECT_EQ(coal->break_chance_percent, 0);
    EXPECT_EQ(coal->orc_ambush_percent, 0);

    // Lapislázuli: medio (2 hits), precio 40, 15% rotura
    const auto lapis = catalog.get_data(ItemType::LAPIS);
    ASSERT_TRUE(lapis.has_value());
    EXPECT_EQ(lapis->hits_required, 2);
    EXPECT_EQ(lapis->sell_price, 40u);
    EXPECT_EQ(lapis->min_room_level, 1);
    EXPECT_EQ(lapis->break_chance_percent, 15);
    EXPECT_EQ(lapis->orc_ambush_percent, 0);

    // Plata: alto (3 hits), precio 50, 10% orcos
    const auto silver = catalog.get_data(ItemType::SILVER);
    ASSERT_TRUE(silver.has_value());
    EXPECT_EQ(silver->hits_required, 3);
    EXPECT_EQ(silver->sell_price, 50u);
    EXPECT_EQ(silver->min_room_level, 1);
    EXPECT_EQ(silver->break_chance_percent, 0);
    EXPECT_EQ(silver->orc_ambush_percent, 10);

    // Oro: muy alto (4 hits), precio 80, desde sala 5
    const auto gold = catalog.get_data(ItemType::GOLD);
    ASSERT_TRUE(gold.has_value());
    EXPECT_EQ(gold->hits_required, 4);
    EXPECT_EQ(gold->sell_price, 80u);
    EXPECT_EQ(gold->min_room_level, 5);
    EXPECT_EQ(gold->break_chance_percent, 0);
    EXPECT_EQ(gold->orc_ambush_percent, 0);
}

TEST(MineralTest, GoldOnlySpawnsFromRoomLevelFive) {
    MineralCatalog catalog;

    EXPECT_FALSE(catalog.can_spawn_in_room(ItemType::GOLD, 1));
    EXPECT_FALSE(catalog.can_spawn_in_room(ItemType::GOLD, 4));
    EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::GOLD, 5));
    EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::GOLD, 10));

    EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::COAL, 1));
    EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::LAPIS, 1));
    EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::SILVER, 1));
}

TEST(MineralTest, CoalRockHitCycle) {
    std::mt19937 gen;
    MineralCatalog catalog;
    MineralRock coal_rock(1, ItemType::COAL, TilePos{2, 3}, catalog);

    EXPECT_FALSE(coal_rock.is_destroyed());
    EXPECT_EQ(coal_rock.get_hits_remaining(), 1);

    MineResult result = coal_rock.hit(1, catalog, gen);
    EXPECT_TRUE(result.rock_destroyed);
    EXPECT_TRUE(coal_rock.is_destroyed());
    EXPECT_EQ(coal_rock.get_hits_remaining(), 0);
    EXPECT_EQ(result.dropped_item, ItemType::COAL);
    EXPECT_EQ(result.quantity, 1u);

    // Golpear una roca destruida no genera nada adicional
    MineResult second_hit = coal_rock.hit(1, catalog, gen);
    EXPECT_FALSE(second_hit.rock_destroyed);
    EXPECT_EQ(second_hit.quantity, 0u);
}

TEST(MineralTest, SilverRockRequiresThreeHits) {
    std::mt19937 gen;
    MineralCatalog catalog;
    MineralRock silver_rock(2, ItemType::SILVER, TilePos{5, 5}, catalog);

    EXPECT_EQ(silver_rock.get_hits_remaining(), 3);

    // Golpe 1
    MineResult hit1 = silver_rock.hit(1, catalog, gen);
    EXPECT_FALSE(hit1.rock_destroyed);
    EXPECT_FALSE(silver_rock.is_destroyed());
    EXPECT_EQ(silver_rock.get_hits_remaining(), 2);

    // Golpe 2
    MineResult hit2 = silver_rock.hit(1, catalog, gen);
    EXPECT_FALSE(hit2.rock_destroyed);
    EXPECT_FALSE(silver_rock.is_destroyed());
    EXPECT_EQ(silver_rock.get_hits_remaining(), 1);

    // Golpe 3: se destruye
    MineResult hit3 = silver_rock.hit(1, catalog, gen);
    EXPECT_TRUE(hit3.rock_destroyed);
    EXPECT_TRUE(silver_rock.is_destroyed());
    EXPECT_EQ(silver_rock.get_hits_remaining(), 0);
    EXPECT_EQ(hit3.dropped_item, ItemType::SILVER);
    EXPECT_EQ(hit3.quantity, 1u);
}
