#include "game/dungeon/dungeon.h"

#include <cstddef>
#include <set>

#include <gtest/gtest.h>

#include "game/dungeon/mineral_catalog.h"
#include "game/dungeon/room.h"
#include "game/game_event_log.h"
#include "game/game_limits.h"
#include "game/world.h"
#include "map/map_parser.h"
#include "map/zone.h"

#include "default_map_zones.h"

namespace {

Map load_test_map() {
    MapParser parser;
    return parser.load(std::string(TEST_MAPS_DIR) + "/prueba_editor.toml");
}

Map load_default_test_map() {
    MapParser parser;
    return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
}

Player make_test_player() {
    return Player(1, "alice", PlayerAppearance{}, 2, Position{1.0f, 1.0f});
}

const Zone* find_dungeon_zone(const Map& map, uint8_t level) {
    for (const Zone& zone: map.zones()) {
        // cppcheck-suppress useStlAlgorithm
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
    dungeon.initialize(map, CombatConfig{});

    // Entrada (nivel 0) + 10 niveles jugables
    EXPECT_EQ(dungeon.get_rooms().size(), 11u);

    for (uint8_t lvl = 0; lvl <= 10; ++lvl) {
        bool found = false;
        // cppcheck-suppress useStlAlgorithm
        for (const auto& room: dungeon.get_rooms()) {
            // cppcheck-suppress useStlAlgorithm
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
    GameEventLog events;
    for (int i = 0; i < 5; ++i) {
        room.hit_rock(player, *dungeon_zone, rock_pos, catalog, events);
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
    room.load_editor_hints(map, *dungeon_zone);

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
    GameEventLog events;
    World world(load_test_map(), events);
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
    GameEventLog events;
    EXPECT_FALSE(room.hit_rock(player, *dungeon_zone, TilePos{4, 4}, catalog, events));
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
    dungeon.initialize(map, CombatConfig{});

    EXPECT_EQ(dungeon.find_room(999), nullptr);
}

TEST(DungeonTest, ChangeLevelClampsToDungeonBounds) {
    Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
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
    GameEventLog events;
    World world(map, events);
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
    GameEventLog events;
    World world(map, events);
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
    GameEventLog events;
    World world(load_test_map(), events);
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

// ============================================================
// INTEGRACION CON EL WORLD: ENEMIGOS
// ============================================================

namespace {

const uint32_t HERO_ID = 1;
const uint32_t SIDEKICK_ID = 2;
const uint8_t SWORD_SLOT = 3;
// Mas enemigos de los que el spawn pone en una sala: si siguen todos, la sala
// no se volvio a poblar.
const std::size_t PLACED_CROWD = 30;

Room& room_of(World& world, uint16_t zone_id) {
    Room* room = world.get_dungeon().find_room(zone_id);
    EXPECT_NE(room, nullptr);
    return *room;
}

const Zone& zone_of(const Map& map, uint16_t zone_id) {
    const Zone* zone = map.find_zone(zone_id);
    EXPECT_NE(zone, nullptr);
    return *zone;
}

// Una celda transitable con su vecina de la derecha tambien libre.
TilePos free_pair_start(const Zone& zone) {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x + 1 < zone.width(); ++x) {
            const bool free = !zone.is_solid_at(x, y) && !zone.is_solid_at(x + 1, y) &&
                              !zone.is_occupied_at(x, y) && !zone.is_occupied_at(x + 1, y) &&
                              zone.find_entity_at(EntityKind::PORTAL, x, y) == nullptr &&
                              zone.find_entity_at(EntityKind::PORTAL, x + 1, y) == nullptr;
            if (free) {
                return TilePos{x, y};
            }
        }
    }
    ADD_FAILURE() << "La zona no tiene dos celdas libres seguidas";
    return TilePos{0, 0};
}

void place_crowd(World& world, const Map& map, uint16_t zone_id) {
    Room& room = room_of(world, zone_id);
    const Zone& zone = zone_of(map, zone_id);
    const TilePos tile = free_pair_start(zone);
    for (std::size_t i = 0; i < PLACED_CROWD; ++i) {
        room.place_enemy(zone, EnemyType::SKELETON, tile);
    }
}

// Deja al jugador parado sobre el portal "next" de la entrada, que lleva al nivel 1.
void stand_on_entrance_portal(World& world, const Map& map, uint32_t id) {
    const EntitySpawn* portal =
            zone_of(map, default_map::ZONE_DUNGEON_ENTRANCE)
                    .find_entity_by_label(EntityKind::PORTAL, PORTAL_NEXT_LABEL);
    ASSERT_NE(portal, nullptr);
    ASSERT_EQ(portal->target_zone, default_map::ZONE_DUNGEON_LEVEL_1);
    world.player(id)->set_zone_id(default_map::ZONE_DUNGEON_ENTRANCE);
    world.player(id)->set_position(Position{portal->x, portal->y});
}

WorldUpdateResult swing_sword_at(World& world, uint32_t id, TilePos tile) {
    world.apply_action(id, Action{.type = ActionType::SELECT_SLOT,
                                  .target_x = 0.0f,
                                  .target_y = 0.0f,
                                  .target_entity_id = 0,
                                  .item_slot = SWORD_SLOT});
    world.apply_action(id, Action{.type = ActionType::USE_TOOL,
                                  .target_x = static_cast<float>(tile.x) + 0.5f,
                                  .target_y = static_cast<float>(tile.y) + 0.5f,
                                  .target_entity_id = 0,
                                  .item_slot = 0});
    return world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
}

}  // namespace

TEST(DungeonWorldTest, EnteringAnEmptyRoomRepopulatesIt) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    place_crowd(world, map, default_map::ZONE_DUNGEON_LEVEL_1);
    stand_on_entrance_portal(world, map, HERO_ID);

    world.update(0.05f);

    ASSERT_EQ(world.player(HERO_ID)->zone_id(), default_map::ZONE_DUNGEON_LEVEL_1);
    EXPECT_LT(room_of(world, default_map::ZONE_DUNGEON_LEVEL_1).get_enemies().size(), PLACED_CROWD);
}

TEST(DungeonWorldTest, EnteringAnOccupiedRoomKeepsItsEnemies) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    ASSERT_TRUE(world.add_player(SIDEKICK_ID, "bob"));
    world.player(SIDEKICK_ID)->set_zone_id(default_map::ZONE_DUNGEON_LEVEL_1);
    world.player(SIDEKICK_ID)->set_position(Position{4.5f, 4.5f});
    place_crowd(world, map, default_map::ZONE_DUNGEON_LEVEL_1);
    stand_on_entrance_portal(world, map, HERO_ID);

    world.update(0.05f);

    ASSERT_EQ(world.player(HERO_ID)->zone_id(), default_map::ZONE_DUNGEON_LEVEL_1);
    EXPECT_GE(room_of(world, default_map::ZONE_DUNGEON_LEVEL_1).get_enemies().size(), PLACED_CROWD);
}

// La entrada no tiene enemigos propios: el unico es el que pone el test.
TEST(DungeonWorldTest, SwordKillsEnemyInTheDungeon) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    const Zone& entrance = zone_of(map, default_map::ZONE_DUNGEON_ENTRANCE);
    const TilePos hero_tile = free_pair_start(entrance);
    const TilePos target{static_cast<uint16_t>(hero_tile.x + 1), hero_tile.y};
    world.player(HERO_ID)->set_zone_id(entrance.id());
    world.player(HERO_ID)->set_position(Position{static_cast<float>(hero_tile.x) + 0.5f,
                                                 static_cast<float>(hero_tile.y) + 0.5f});
    const Enemy* skeleton =
            room_of(world, entrance.id()).place_enemy(entrance, EnemyType::SKELETON, target);

    for (int swing = 0; swing < 20 && skeleton->is_alive(); ++swing) {
        swing_sword_at(world, HERO_ID, target);
    }

    EXPECT_FALSE(skeleton->is_alive());
    EXPECT_LT(world.player(HERO_ID)->get_energy(), world.player(HERO_ID)->get_max_energy());
}

TEST(DungeonWorldTest, SwordHitRecordsEnemyHitEvent) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    const Zone& entrance = zone_of(map, default_map::ZONE_DUNGEON_ENTRANCE);
    const TilePos hero_tile = free_pair_start(entrance);
    const TilePos target{static_cast<uint16_t>(hero_tile.x + 1), hero_tile.y};
    world.player(HERO_ID)->set_zone_id(entrance.id());
    world.player(HERO_ID)->set_position(Position{static_cast<float>(hero_tile.x) + 0.5f,
                                                 static_cast<float>(hero_tile.y) + 0.5f});
    const Enemy* skeleton =
            room_of(world, entrance.id()).place_enemy(entrance, EnemyType::SKELETON, target);

    swing_sword_at(world, HERO_ID, target);
    const std::vector<GameEvent> recorded = events.take();

    ASSERT_TRUE(skeleton->is_alive());
    ASSERT_EQ(recorded.size(), 1u);
    const GameEvent& event = recorded[0];
    EXPECT_EQ(event.type, GameEventType::ENEMY_HIT);
    EXPECT_EQ(event.actor_id, HERO_ID);
    EXPECT_EQ(event.zone_id, entrance.id());
    EXPECT_EQ(event.tile_x, target.x);
    EXPECT_EQ(event.tile_y, target.y);
}

TEST(DungeonWorldTest, SwordKillRecordsEnemyKilledEvent) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    const Zone& entrance = zone_of(map, default_map::ZONE_DUNGEON_ENTRANCE);
    const TilePos hero_tile = free_pair_start(entrance);
    const TilePos target{static_cast<uint16_t>(hero_tile.x + 1), hero_tile.y};
    world.player(HERO_ID)->set_zone_id(entrance.id());
    world.player(HERO_ID)->set_position(Position{static_cast<float>(hero_tile.x) + 0.5f,
                                                 static_cast<float>(hero_tile.y) + 0.5f});
    const Enemy* skeleton =
            room_of(world, entrance.id()).place_enemy(entrance, EnemyType::SKELETON, target);

    std::vector<GameEvent> last_swing_events;
    for (int swing = 0; swing < 20 && skeleton->is_alive(); ++swing) {
        swing_sword_at(world, HERO_ID, target);
        last_swing_events = events.take();
    }

    ASSERT_FALSE(skeleton->is_alive());
    ASSERT_EQ(last_swing_events.size(), 1u);
    // cppcheck-suppress containerOutOfBounds
    EXPECT_EQ(last_swing_events[0].type, GameEventType::ENEMY_KILLED);
}

TEST(DungeonWorldTest, SwordMissRecordsNoEvent) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    const Zone& entrance = zone_of(map, default_map::ZONE_DUNGEON_ENTRANCE);
    const TilePos hero_tile = free_pair_start(entrance);
    const TilePos target{static_cast<uint16_t>(hero_tile.x + 1), hero_tile.y};
    world.player(HERO_ID)->set_zone_id(entrance.id());
    world.player(HERO_ID)->set_position(Position{static_cast<float>(hero_tile.x) + 0.5f,
                                                 static_cast<float>(hero_tile.y) + 0.5f});

    swing_sword_at(world, HERO_ID, target);

    EXPECT_TRUE(events.take().empty());
}

TEST(DungeonWorldTest, SwordOutsideTheDungeonDoesNothing) {
    const Map map = load_test_map();
    GameEventLog events;
    World world(map, events);
    ASSERT_TRUE(world.add_player(HERO_ID, "alice"));
    world.player(HERO_ID)->set_zone_id(default_map::ZONE_FARM);
    world.player(HERO_ID)->set_position(Position{5.5f, 5.5f});
    const uint16_t energy = world.player(HERO_ID)->get_energy();

    swing_sword_at(world, HERO_ID, TilePos{6, 5});

    EXPECT_EQ(world.player(HERO_ID)->get_energy(), energy);
}

TEST(DungeonWorldTest, WorldSnapshotOnlyIncludesOccupiedRooms) {
    GameEventLog events;
    World world(load_test_map(), events);
    ASSERT_TRUE(world.add_player(1, "alice"));

    // En la granja: ninguna sala tiene jugadores, no viaja ningun enemigo.
    WorldSnapshot from_farm;
    world.fill_snapshot(from_farm);
    EXPECT_TRUE(from_farm.enemies.empty());

    const Room* room = world.get_dungeon().find_room(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(room, nullptr);
    ASSERT_GT(room->get_enemies().size(), 0u);
    world.player(1)->set_zone_id(default_map::ZONE_DUNGEON_LEVEL_1);

    // En el nivel 1: solo los enemigos de esa sala.
    WorldSnapshot from_room;
    world.fill_snapshot(from_room);
    EXPECT_EQ(from_room.enemies.size(), room->get_enemies().size());
    for (const EnemySnapshot& enemy: from_room.enemies) {
        EXPECT_EQ(enemy.zone_id, default_map::ZONE_DUNGEON_LEVEL_1);
    }
}

TEST(DungeonTest, MineralsAreSolidInDefaultMap) {
    Map map = load_default_test_map();
    Zone* dungeon_zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;
    room.spawn_minerals(*dungeon_zone, catalog, 5);

    ASSERT_FALSE(room.get_rocks().empty());
    for (const MineralRock& rock: room.get_rocks()) {
        const TilePos position = rock.get_position();
        EXPECT_TRUE(dungeon_zone->is_solid_at(position.x, position.y));
    }
}

TEST(DungeonTest, MineralsAvoidReservedArrivalAndNextPortalFront) {
    Map map = load_test_map();
    Zone* dungeon_zone = map.find_zone(8);
    ASSERT_NE(dungeon_zone, nullptr);

    Room room(dungeon_zone->id(), dungeon_zone->dungeon_level());
    MineralCatalog catalog;
    const std::set<TilePos> reserved{TilePos(8, 4), TilePos(8, 13)};

    room.spawn_minerals(*dungeon_zone, catalog, 255, reserved);

    ASSERT_FALSE(room.get_rocks().empty());
    for (const MineralRock& rock: room.get_rocks()) {
        EXPECT_FALSE(reserved.contains(rock.get_position()));
    }
}

TEST(DungeonTest, ReservesArrivalAndNextPortalFrontForEveryRoom) {
    Map map("reserved_map");

    Tile wall;
    wall.id = "wall";
    wall.layer = TileLayer::BACKGROUND;
    wall.is_solid = true;
    wall.glyph = "##";
    const uint16_t wall_index = map.add_tile(wall);
    const uint16_t ground_index = static_cast<uint16_t>(map.tile_index_of("ground"));

    Zone target_zone(8, ZoneType::DUNGEON, 1, 4, 4);
    map.add_zone(target_zone);
    Zone source_zone(5, ZoneType::DUNGEON, 0, 4, 4);
    map.add_zone(source_zone);

    Zone* target = map.find_zone(target_zone.id());
    Zone* source = map.find_zone(source_zone.id());
    ASSERT_NE(target, nullptr);
    ASSERT_NE(source, nullptr);

    for (uint16_t y = 0; y < target->height(); ++y) {
        for (uint16_t x = 0; x < target->width(); ++x) {
            target->set_tile(x, y, TileLayer::BACKGROUND, wall_index);
        }
    }
    target->set_tile(2, 2, TileLayer::BACKGROUND, ground_index);
    target->set_tile(1, 2, TileLayer::BACKGROUND, ground_index);

    EntitySpawn arrival_portal;
    arrival_portal.kind = EntityKind::PORTAL;
    arrival_portal.label = PORTAL_NEXT_LABEL;
    arrival_portal.x = 0.5f;
    arrival_portal.y = 0.5f;
    arrival_portal.target_zone = target_zone.id();
    arrival_portal.target_x = 2.5f;
    arrival_portal.target_y = 2.5f;
    source->add_entity(arrival_portal);

    EntitySpawn next_portal;
    next_portal.kind = EntityKind::PORTAL;
    next_portal.label = PORTAL_NEXT_LABEL;
    next_portal.x = 1.5f;
    next_portal.y = 3.5f;
    next_portal.target_zone = source_zone.id();
    next_portal.target_x = 0.5f;
    next_portal.target_y = 0.5f;
    target->add_entity(next_portal);

    Dungeon dungeon;
    dungeon.initialize(map, CombatConfig{});

    Room* room = dungeon.find_room(target_zone.id());
    ASSERT_NE(room, nullptr);
    EXPECT_TRUE(room->get_rocks().empty());

    dungeon.reset_room(*target, map);
    EXPECT_TRUE(room->get_rocks().empty());
}
