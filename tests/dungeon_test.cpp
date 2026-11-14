#include "game/dungeon/dungeon.h"

#include <gtest/gtest.h>

#include "game/dungeon/mineral_catalog.h"
#include "game/dungeon/room.h"
#include "game/world.h"
#include "map/map_parser.h"
#include "map/zone.h"

#include "default_map_zones.h"

namespace {

Map load_test_map() {
    MapParser parser;
    return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
}

Player make_test_player() {
    return Player(1, "alice", PlayerAppearance{}, 2, Position{1.0f, 1.0f});
}

const Zone* find_dungeon_zone(const Map& map, uint8_t level) {
    for (const Zone& zone: map.zones()) {
        if (zone.type() == ZoneType::DUNGEON && zone.dungeon_level() == level) {
            return &zone;
        }
    }
    return nullptr;
}

}  // namespace

TEST(DungeonTest, InitializesDungeonRoomsFromMap) {
    Map map = load_test_map();
    Dungeon dungeon;
    dungeon.initialize(map);

    // Entrada (nivel 0) + 10 niveles jugables
    EXPECT_EQ(dungeon.get_rooms().size(), 11u);

    for (uint8_t lvl = 0; lvl <= 10; ++lvl) {
        bool found = false;
        for (const auto& room: dungeon.get_rooms()) {
            if (room.get_level() == lvl) {
                found = true;
                break;
            }
        }
        EXPECT_TRUE(found) << "Falta el nivel " << static_cast<int>(lvl);
    }
}

TEST(DungeonTest, MineralsSpawnOnlyOnWalkableTiles) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;

    room.spawn_minerals(*dungeon_zone, catalog, 5);

    EXPECT_GT(room.get_rocks().size(), 0u);
    for (const auto& rock: room.get_rocks()) {
        const TilePos pos = rock.get_position();
        // La roca al colocarse vuelve sólida la celda
        EXPECT_TRUE(dungeon_zone->is_solid_at(pos.x, pos.y));
    }
}

TEST(DungeonTest, DestroyingRockClearsSolidTile) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;

    room.spawn_minerals(*dungeon_zone, catalog, 1);
    ASSERT_EQ(room.get_rocks().size(), 1u);

    const TilePos rock_pos = room.get_rocks()[0].get_position();
    EXPECT_TRUE(dungeon_zone->is_solid_at(rock_pos.x, rock_pos.y));

    Player player = make_test_player();

    // Golpear hasta destruir (máximo 3 golpes para plata/oro/carbón)
    for (int i = 0; i < 5; ++i) {
        room.hit_rock(player, *dungeon_zone, rock_pos, catalog);
    }

    // Al destruirse, la celda vuelve a ser transitable
    EXPECT_FALSE(dungeon_zone->is_solid_at(rock_pos.x, rock_pos.y));
}

TEST(DungeonTest, GoldOnlySpawnsFromLevelFive) {
    MineralCatalog catalog;

    for (uint16_t lvl = 1; lvl < 5; ++lvl) {
        EXPECT_FALSE(catalog.can_spawn_in_room(ItemType::GOLD, lvl));
        const auto available = catalog.available_types_for_room(lvl);
        for (ItemType type: available) {
            EXPECT_NE(type, ItemType::GOLD);
        }
    }

    for (uint16_t lvl = 5; lvl <= 10; ++lvl) {
        EXPECT_TRUE(catalog.can_spawn_in_room(ItemType::GOLD, lvl));
    }
}

TEST(DungeonTest, ChestInteractionAwardsGoldOnce) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    // El nivel 1 del mapa ya trae un cofre: se usa ese.
    const EntitySpawn* chest_entity = dungeon_zone->find_entity(EntityKind::CHEST);
    ASSERT_NE(chest_entity, nullptr);
    const TilePos chest_tile{static_cast<uint16_t>(chest_entity->x),
                             static_cast<uint16_t>(chest_entity->y)};

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    room.load_editor_hints(*dungeon_zone);

    ASSERT_EQ(room.get_chests().size(), 1u);
    EXPECT_FALSE(room.get_chests()[0].opened);

    Player player = make_test_player();
    const uint32_t initial_gold = player.get_gold();

    // Primera apertura: exitosa y suma oro
    EXPECT_TRUE(room.open_chest(player, chest_tile));
    EXPECT_GT(player.get_gold(), initial_gold);
    EXPECT_TRUE(room.get_chests()[0].opened);

    // Segunda apertura: rechazada porque ya está abierto
    const uint32_t gold_after_first = player.get_gold();
    EXPECT_FALSE(room.open_chest(player, chest_tile));
    EXPECT_EQ(player.get_gold(), gold_after_first);
}

TEST(DungeonTest, WorldIntegratesDungeonAndRegeneratesOnDayAdvance) {
    World world(load_test_map());
    EXPECT_EQ(world.get_dungeon().get_rooms().size(), 11u);

    // Avance de día no debe crashear y debe ejecutar la regeneración
    EXPECT_NO_THROW(world.advance_day());
    EXPECT_EQ(world.get_dungeon().get_rooms().size(), 11u);
}

TEST(DungeonTest, HitEmptyTileReturnsFalse) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;
    Player player = make_test_player();

    // Celda vacía sin rocas
    EXPECT_FALSE(room.hit_rock(player, *dungeon_zone, TilePos{4, 4}, catalog));
}

TEST(DungeonTest, MineralsNeverSpawnOnPortalTiles) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;

    room.spawn_minerals(*dungeon_zone, catalog, 10);

    for (const auto& rock: room.get_rocks()) {
        const TilePos pos = rock.get_position();
        for (const auto& entity: dungeon_zone->entities()) {
            if (entity.kind == EntityKind::PORTAL) {
                const uint16_t portal_x = static_cast<uint16_t>(entity.x);
                const uint16_t portal_y = static_cast<uint16_t>(entity.y);
                EXPECT_FALSE(pos.x == portal_x && pos.y == portal_y)
                        << "Mineral spawneó sobre un portal en (" << pos.x << ", " << pos.y << ")";
            }
        }
    }
}

TEST(DungeonTest, ChestOnEmptyTileReturnsFalse) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    Player player = make_test_player();

    EXPECT_FALSE(room.open_chest(player, TilePos{5, 5}));
}

TEST(DungeonTest, FindRoomWithInvalidZoneReturnsNullptr) {
    Map map = load_test_map();
    Dungeon dungeon;
    dungeon.initialize(map);

    EXPECT_EQ(dungeon.find_room(999), nullptr);
}

TEST(DungeonTest, ChangeLevelClampsToDungeonBounds) {
    Map map = load_test_map();
    World world(map);
    ASSERT_TRUE(world.add_player(1, "alice"));

    const Zone* level_one = find_dungeon_zone(map, 1);
    ASSERT_NE(level_one, nullptr);
    world.player(1)->set_zone_id(level_one->id());

    world.advance_player_dungeon_level(1, -1000);

    const Zone* entrance = map.find_zone(world.player(1)->zone_id());
    ASSERT_NE(entrance, nullptr);
    EXPECT_EQ(entrance->dungeon_level(), DUNGEON_ENTRANCE_LEVEL);
    EXPECT_FLOAT_EQ(world.player(1)->position().x, 2.5f);
    EXPECT_FLOAT_EQ(world.player(1)->position().y, 1.5f);

    world.advance_player_dungeon_level(1, 1000);

    const Zone* last_level = map.find_zone(world.player(1)->zone_id());
    ASSERT_NE(last_level, nullptr);
    EXPECT_EQ(last_level->dungeon_level(), DUNGEON_LAST_LEVEL);
    EXPECT_FLOAT_EQ(world.player(1)->position().x, 1.5f);
    EXPECT_FLOAT_EQ(world.player(1)->position().y, 2.5f);
}

TEST(DungeonTest, ChangeLevelDoesNotMoveWhenAlreadyAtClampedLevel) {
    Map map = load_test_map();
    World world(map);
    ASSERT_TRUE(world.add_player(1, "alice"));

    const Zone* entrance = find_dungeon_zone(map, DUNGEON_ENTRANCE_LEVEL);
    ASSERT_NE(entrance, nullptr);
    world.player(1)->set_zone_id(entrance->id());
    world.player(1)->set_position(Position{4.0f, 3.0f});

    world.advance_player_dungeon_level(1, -1);

    EXPECT_EQ(world.player(1)->zone_id(), entrance->id());
    EXPECT_FLOAT_EQ(world.player(1)->position().x, 4.0f);
    EXPECT_FLOAT_EQ(world.player(1)->position().y, 3.0f);

    const Zone* last_level = find_dungeon_zone(map, DUNGEON_LAST_LEVEL);
    ASSERT_NE(last_level, nullptr);
    world.player(1)->set_zone_id(last_level->id());
    world.player(1)->set_position(Position{4.0f, 3.0f});

    world.advance_player_dungeon_level(1, 1);

    EXPECT_EQ(world.player(1)->zone_id(), last_level->id());
    EXPECT_FLOAT_EQ(world.player(1)->position().x, 4.0f);
    EXPECT_FLOAT_EQ(world.player(1)->position().y, 3.0f);
}

TEST(DungeonTest, ChangeLevelMovesByRequestedDeltaWithinBounds) {
    Map map = load_test_map();
    World world(map);
    ASSERT_TRUE(world.add_player(1, "alice"));

    const Zone* level_one = find_dungeon_zone(map, 1);
    ASSERT_NE(level_one, nullptr);
    world.player(1)->set_zone_id(level_one->id());

    world.advance_player_dungeon_level(1, 2);

    const Zone* destination = map.find_zone(world.player(1)->zone_id());
    ASSERT_NE(destination, nullptr);
    EXPECT_EQ(destination->dungeon_level(), 3);
}

TEST(DungeonTest, PickaxeOutsideDungeonDoesNotHitDungeonRooms) {
    World world(load_test_map());
    ASSERT_TRUE(world.add_player(1, "alice"));

    // Jugador en la granja (zona 0)
    world.player(1)->set_zone_id(default_map::ZONE_FARM);
    world.player(1)->set_position(Position{5.0f, 5.0f});

    // Acción de usar herramienta en la granja
    const Action pick_action{
            .type = ActionType::USE_TOOL,
            .target_x = 5.0f,
            .target_y = 6.0f,
            .target_entity_id = 0,
            .item_slot = 0,
    };

    EXPECT_NO_THROW(world.apply_action(1, pick_action));

    // Las salas de la mazmorra no deben verse afectadas (la entrada nivel 0 no tiene rocas;
    // niveles 1..10 tienen 5)
    for (const auto& room: world.get_dungeon().get_rooms()) {
        if (room.get_level() == 0) {
            EXPECT_EQ(room.get_rocks().size(), 0u);
        } else {
            EXPECT_EQ(room.get_rocks().size(), 5u);
        }
    }
}
