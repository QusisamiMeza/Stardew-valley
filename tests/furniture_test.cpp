#include "game/farm/furniture.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/farm.h"
#include "game/farm/farming_system.h"
#include "game/farm/furniture_system.h"
#include "game/player.h"
#include "game/player_registry.h"
#include "game/utils/position.h"
#include "game/utils/tile_pos.h"
#include "map/map.h"
#include "map/map_parser.h"

#include "default_map_zones.h"

namespace {

const uint32_t HERO_ID = 1;
const uint16_t ENERGY_COST = 2;

Map load_test_map() { return MapParser().load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

Position center_of(TilePos tile) {
    return Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 0.5f);
}

TilePos right_of(TilePos tile) { return TilePos{static_cast<uint16_t>(tile.x + 1), tile.y}; }

bool is_free(const Zone& zone, uint16_t x, uint16_t y) {
    return !zone.is_solid_at(x, y) && !zone.is_occupied_at(x, y) &&
           zone.find_entity_at(EntityKind::PORTAL, x, y) == nullptr &&
           zone.find_entity_at(EntityKind::BED, x, y) == nullptr &&
           zone.find_entity_at(EntityKind::NPC, x, y) == nullptr;
}

std::optional<TilePos> find_free_pair(const Zone& zone) {
    for (uint16_t y = 1; y + 1 < zone.height(); ++y) {
        for (uint16_t x = 1; x + 2 < zone.width(); ++x) {
            if (is_free(zone, x, y) && is_free(zone, x + 1, y)) {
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

class FurnitureSystemTest: public ::testing::Test {
protected:
    Map map = load_test_map();
    Zone* house = nullptr;
    Zone* farm_zone = nullptr;
    Farm farm;
    PlayerRegistry players;
    FurnitureSystem furniture;
    TilePos piece_tile{0, 0};

    void SetUp() override {
        house = map.find_zone(default_map::ZONE_HOUSE);
        farm_zone = map.find_zone(default_map::ZONE_FARM);
        ASSERT_NE(house, nullptr);
        ASSERT_NE(farm_zone, nullptr);
        farm.configure_furniture_zone(*house);
        farm.configure_furniture_zone(*farm_zone);

        const std::optional<TilePos> pair = find_free_pair(*house);
        ASSERT_TRUE(pair.has_value()) << "La casa no tiene dos celdas libres juntas";
        piece_tile = *pair;

        players.add(Player(HERO_ID, "hero", PlayerAppearance{}, house->id(),
                           center_of(right_of(piece_tile))));
    }

    Player& hero() { return *players.find(HERO_ID); }
};

}  // namespace

TEST_F(FurnitureSystemTest, APlayerCanPlaceFurnitureInTheHouse) {
    hero().add_item(ItemType::FURNITURE_TABLE, 1);
    const uint16_t energy_before = hero().get_energy();

    EXPECT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile,
                                ItemType::FURNITURE_TABLE, ENERGY_COST));

    const Furniture* piece = farm.furniture_at(house->id(), piece_tile);
    ASSERT_NE(piece, nullptr);
    EXPECT_EQ(piece->get_tile(), piece_tile);
    EXPECT_EQ(piece->get_zone_id(), house->id());
    EXPECT_EQ(piece->get_type(), ItemType::FURNITURE_TABLE);
    EXPECT_EQ(hero().count_item(ItemType::FURNITURE_TABLE), 0u);
    EXPECT_EQ(hero().get_energy(), energy_before - ENERGY_COST);
}

TEST_F(FurnitureSystemTest, APlayerCanPlaceFurnitureOnTheFarm) {
    const std::optional<TilePos> pair = find_free_pair(*farm_zone);
    ASSERT_TRUE(pair.has_value());
    const TilePos tile = *pair;
    players.add(Player(2, "other", PlayerAppearance{}, farm_zone->id(), center_of(right_of(tile))));
    farm.configure_furniture_zone(*farm_zone);

    hero().add_item(ItemType::FURNITURE_STATUE, 1);
    EXPECT_TRUE(furniture.place(farm, hero(), players, *farm_zone, tile, ItemType::FURNITURE_STATUE,
                                ENERGY_COST));

    EXPECT_NE(farm.furniture_at(farm_zone->id(), tile), nullptr);
}

TEST_F(FurnitureSystemTest, FurnitureDoesNotAddABody) {
    const std::size_t bodies_before = [] {
        std::vector<const Body*> bodies;
        Farm fresh;
        fresh.collect_bodies(bodies);
        return bodies.size();
    }();
    hero().add_item(ItemType::FURNITURE_CHAIR, 1);
    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);
    const std::size_t before = bodies.size();

    ASSERT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile,
                                ItemType::FURNITURE_CHAIR, ENERGY_COST));

    bodies.clear();
    farm.collect_bodies(bodies);
    EXPECT_EQ(bodies.size(), before);
    EXPECT_EQ(bodies.size(), bodies_before);
}

TEST_F(FurnitureSystemTest, TwoPiecesCannotShareATile) {
    hero().add_item(ItemType::FURNITURE_TABLE, 1);
    ASSERT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile,
                                ItemType::FURNITURE_TABLE, ENERGY_COST));
    hero().add_item(ItemType::FURNITURE_VASE, 1);

    EXPECT_FALSE(furniture.place(farm, hero(), players, *house, piece_tile,
                                 ItemType::FURNITURE_VASE, ENERGY_COST));
    EXPECT_EQ(hero().count_item(ItemType::FURNITURE_VASE), 1u);
}

TEST_F(FurnitureSystemTest, CannotPlaceOnSolidTilesOrOutsideHouseAndFarm) {
    const std::optional<TilePos> solid = find_solid(*house);
    ASSERT_TRUE(solid.has_value());
    hero().add_item(ItemType::FURNITURE_PLANT, 3);

    EXPECT_FALSE(furniture.place(farm, hero(), players, *house, *solid, ItemType::FURNITURE_PLANT,
                                 ENERGY_COST));
    Zone* town = map.find_zone(default_map::ZONE_TOWN);
    ASSERT_NE(town, nullptr);
    EXPECT_FALSE(furniture.place(farm, hero(), players, *town, piece_tile,
                                 ItemType::FURNITURE_PLANT, ENERGY_COST));
    EXPECT_EQ(hero().count_item(ItemType::FURNITURE_PLANT), 3u);
}

TEST_F(FurnitureSystemTest, CannotPlaceOnATilledFarmTile) {
    const std::optional<TilePos> pair = find_free_pair(*farm_zone);
    ASSERT_TRUE(pair.has_value());
    const TilePos tile = *pair;
    players.add(Player(2, "other", PlayerAppearance{}, farm_zone->id(), center_of(right_of(tile))));
    farm.till(tile);
    hero().add_item(ItemType::FURNITURE_SHRUB, 1);

    EXPECT_FALSE(furniture.place(farm, hero(), players, *farm_zone, tile, ItemType::FURNITURE_SHRUB,
                                 ENERGY_COST));
}

TEST_F(FurnitureSystemTest, PlacedFurnitureAppearsInTheSnapshot) {
    hero().add_item(ItemType::FURNITURE_LAMP, 1);
    ASSERT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile, ItemType::FURNITURE_LAMP,
                                ENERGY_COST));

    WorldSnapshot snapshot;
    farm.fill_snapshot(snapshot, 0);
    const auto it = std::find_if(snapshot.objects.begin(), snapshot.objects.end(),
                                 [this](const WorldObjectSnapshot& object) {
                                     return object.zone_id == house->id() &&
                                            object.type == ObjectType::FURNITURE;
                                 });
    ASSERT_NE(it, snapshot.objects.end());
    EXPECT_EQ(it->item_type, ItemType::FURNITURE_LAMP);
    EXPECT_FLOAT_EQ(it->pos_x, static_cast<float>(piece_tile.x));
    EXPECT_FLOAT_EQ(it->pos_y, static_cast<float>(piece_tile.y));
}

TEST_F(FurnitureSystemTest, PlacedFurnitureSurvivesSaveAndRestore) {
    hero().add_item(ItemType::FURNITURE_PAINTING, 1);
    ASSERT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile,
                                ItemType::FURNITURE_PAINTING, ENERGY_COST));

    const std::vector<FurnitureSave> saved = farm.furniture_to_save();
    ASSERT_EQ(saved.size(), 1u);
    ASSERT_NE(saved[0].object_id, 0u);

    Farm restored;
    restored.configure_furniture_zone(*house);
    restored.configure_furniture_zone(*farm_zone);
    restored.restore_furniture(saved);

    const Furniture* piece = restored.furniture_at(house->id(), piece_tile);
    ASSERT_NE(piece, nullptr);
    EXPECT_EQ(piece->get_type(), ItemType::FURNITURE_PAINTING);
    EXPECT_EQ(piece->get_object_id(), saved[0].object_id);
}

TEST_F(FurnitureSystemTest, CannotPlaceAChestOnAFurnitureTile) {
    hero().add_item(ItemType::FURNITURE_TABLE, 1);
    ASSERT_TRUE(furniture.place(farm, hero(), players, *house, piece_tile,
                                ItemType::FURNITURE_TABLE, ENERGY_COST));

    EXPECT_FALSE(farm.place_chest(piece_tile, house->id()));
    EXPECT_EQ(farm.chest_at(house->id(), piece_tile), nullptr);
}

TEST_F(FurnitureSystemTest, CannotTillUnderFurniture) {
    const std::optional<TilePos> pair = find_free_pair(*farm_zone);
    ASSERT_TRUE(pair.has_value());
    const TilePos tile = *pair;
    players.add(Player(2, "other", PlayerAppearance{}, farm_zone->id(), center_of(right_of(tile))));
    farm.configure_furniture_zone(*farm_zone);
    hero().add_item(ItemType::FURNITURE_STATUE, 1);
    ASSERT_TRUE(furniture.place(farm, hero(), players, *farm_zone, tile, ItemType::FURNITURE_STATUE,
                                ENERGY_COST));

    FarmingSystem farming_system;
    GameEventLog events;
    const uint16_t energy_before = hero().get_energy();
    farming_system.till(farm, hero(), *farm_zone, tile, ENERGY_COST, events);

    EXPECT_FALSE(farm.is_tilled(tile));
    EXPECT_EQ(hero().get_energy(), energy_before);
}

TEST_F(FurnitureSystemTest, CannotPlantUnderFurniture) {
    const std::optional<TilePos> pair = find_free_pair(*farm_zone);
    ASSERT_TRUE(pair.has_value());
    const TilePos tile = *pair;
    farm.configure_furniture_zone(*farm_zone);

    // Estado artificial: un save viejo podria traer suelo labrado y un mueble
    // en la misma celda. Plantar debajo del mueble debe seguir prohibido.
    farm.till(tile);
    ASSERT_TRUE(farm.place_furniture(tile, farm_zone->id(), ItemType::FURNITURE_STATUE));

    FarmingSystem farming_system;
    const uint16_t energy_before = hero().get_energy();
    farming_system.plant(farm, hero(), *farm_zone, tile, CropType::STRAWBERRY, ENERGY_COST, 0);

    EXPECT_EQ(farm.crop_at(tile), CropType::NONE);
    EXPECT_EQ(hero().get_energy(), energy_before);
}
