#include "game/dungeon/room.h"

#include <cstdint>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "config/combat_config.h"
#include "game/dungeon/mineral_catalog.h"
#include "game/game_event_log.h"
#include "game/movement_system.h"
#include "game/player.h"
#include "game/player_registry.h"
#include "game/utils/position.h"
#include "game/utils/tile_pos.h"
#include "map/map.h"
#include "map/map_parser.h"

#include "default_map_zones.h"

namespace {

const uint16_t OTHER_ZONE = default_map::ZONE_FARM;
const uint32_t HERO_ID = 1;
const uint32_t SIDEKICK_ID = 2;
const uint16_t LETHAL_DAMAGE = 1000;
// Paso de simulacion: un poco mas fino que el TICK del GameLoop.
const float TICK_SECONDS = 0.05f;
// Repeticiones del spawn al azar por sala.
const int SPAWN_RUNS = 50;
// Repeticiones para los drops al azar (ver enemy_test.cpp).
const int DROP_TRIALS = 200;
// Ancho del corredor libre que piden los tests: el enemigo en la primera celda
// y los jugadores hasta tres celdas a la derecha.
const uint16_t CORRIDOR_LENGTH = 7;

Map load_test_map() {
    MapParser parser;
    return parser.load(std::string(TEST_MAPS_DIR) + "/prueba_editor.toml");
}

Position center_of(TilePos tile) {
    return Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 0.5f);
}

TilePos tile_of(Position pos) { return TilePos{tile_coord(pos.x), tile_coord(pos.y)}; }

TilePos right_of(TilePos tile, uint16_t steps) {
    return TilePos{static_cast<uint16_t>(tile.x + steps), tile.y};
}

bool is_free_cell(const Zone& zone, uint16_t x, uint16_t y) {
    return zone.in_bounds(x, y) && !zone.is_solid_at(x, y) && !zone.is_occupied_at(x, y) &&
           zone.find_entity_at(EntityKind::PORTAL, x, y) == nullptr;
}

// La celda izquierda de un corredor horizontal libre, con una fila libre
// arriba y otra abajo, para que nadie choque contra una pared en los tests.
std::optional<TilePos> find_corridor(const Zone& zone) {
    for (uint16_t y = 1; y + 1 < zone.height(); ++y) {
        for (uint16_t x = 0; x + CORRIDOR_LENGTH < zone.width(); ++x) {
            bool free = true;
            for (uint16_t dy = 0; dy < 3 && free; ++dy) {
                for (uint16_t dx = 0; dx < CORRIDOR_LENGTH && free; ++dx) {
                    free = is_free_cell(zone, x + dx, y - 1 + dy);
                }
            }
            if (free) {
                return TilePos{x, y};
            }
        }
    }
    return std::nullopt;
}

// La sala de nivel 1 sin nada adentro: los tests ponen los enemigos a mano.
class RoomTest: public ::testing::Test {
protected:
    Map map = load_test_map();
    Zone* zone = nullptr;
    TilePos start{0, 0};
    PlayerRegistry players;
    MovementSystem movement;
    std::mt19937 gen;

    void SetUp() override {
        zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
        ASSERT_NE(zone, nullptr);
        const std::optional<TilePos> corridor = find_corridor(*zone);
        ASSERT_TRUE(corridor.has_value()) << "La sala no tiene un corredor libre";
        start = *corridor;
    }

    Room make_room() { return Room(zone->id(), zone->dungeon_level()); }

    Player& add_player(uint32_t id, TilePos tile) {
        players.add(Player(id, "p" + std::to_string(id), PlayerAppearance{}, zone->id(),
                           center_of(tile)));
        return *players.find(id);
    }

    // Avanza la sala como lo hace el World: arma los obstaculos y despues
    // corre el tick de enemigos y proyectiles.
    void run(Room& room, float seconds) {
        for (float elapsed = 0.0f; elapsed < seconds; elapsed += TICK_SECONDS) {
            std::vector<const Body*> obstacles;
            players.collect_bodies(obstacles);
            room.collect_enemy_bodies(obstacles);
            room.advance_simulation(TICK_SECONDS, *zone, players, obstacles, movement);
        }
    }

    // Golpea con la espada hasta matar, sin gastar energia.
    void kill_with_sword(Room& room, Player& hero, TilePos tile) {
        while (room.hit_enemy(hero, tile, 0).hit_occurred) {}
    }
};

uint32_t count_item(const Player& player, ItemType type) {
    uint32_t total = 0;
    const Inventory inventory = player.to_inventory();
    for (const InventorySlot& slot: inventory.slots) {
        // cppcheck-suppress useStlAlgorithm
        if (slot.type == type) {
            // cppcheck-suppress useStlAlgorithm
            total += slot.quantity;
        }
    }
    return total;
}

}  // namespace

// ============================================================
// SPAWN AL AZAR
// ============================================================

TEST(RoomSpawnTest, SpawnRespectsRoomRules) {
    Map map = load_test_map();
    MineralCatalog catalog;
    const CombatConfig config;

    for (Zone& zone: map.zones()) {
        if (zone.type() != ZoneType::DUNGEON) {
            continue;
        }
        const uint8_t level = zone.dungeon_level();
        Room room(zone.id(), level);
        room.load_editor_hints(map, zone);

        for (int run = 0; run < SPAWN_RUNS; ++run) {
            room.spawn_minerals(zone, catalog, 5);
            room.spawn_enemies(zone);
            const auto& enemies = room.get_enemies();

            if (level == DUNGEON_ENTRANCE_LEVEL) {
                EXPECT_TRUE(enemies.empty()) << "La entrada tiene enemigos";
                continue;
            }

            std::set<TilePos> rock_tiles;
            for (const MineralRock& rock: room.get_rocks()) {
                rock_tiles.insert(rock.get_position());
            }
            std::set<TilePos> chest_tiles;
            for (const DungeonChest& chest: room.get_chests()) {
                chest_tiles.insert(chest.position);
            }

            std::set<TilePos> taken;
            std::set<uint32_t> ids;
            std::map<EnemyType, int> per_type;
            for (const auto& enemy: enemies) {
                const TilePos tile = tile_of(enemy->position());
                const std::string where = "nivel " + std::to_string(level) + " celda (" +
                                          std::to_string(tile.x) + ", " + std::to_string(tile.y) +
                                          ")";

                EXPECT_EQ(enemy->get_zone_id(), zone.id()) << where;
                EXPECT_FALSE(zone.is_solid_at(tile.x, tile.y)) << "Sobre algo solido: " << where;
                EXPECT_EQ(zone.find_entity_at(EntityKind::PORTAL, tile.x, tile.y), nullptr)
                        << "Sobre un portal: " << where;
                EXPECT_EQ(rock_tiles.count(tile), 0u) << "Sobre una roca: " << where;
                EXPECT_EQ(chest_tiles.count(tile), 0u) << "Sobre un cofre: " << where;
                EXPECT_TRUE(taken.insert(tile).second) << "Dos enemigos en " << where;
                EXPECT_TRUE(ids.insert(enemy->get_id()).second) << "Id repetido en " << where;
                EXPECT_GE(level, config.for_type(enemy->get_type()).min_room_level)
                        << "Tipo antes de su nivel: " << where;
                ++per_type[enemy->get_type()];
            }

            EXPECT_LE(per_type[EnemyType::SKULL], 1) << "nivel " << static_cast<int>(level);
            EXPECT_EQ(per_type[EnemyType::MALE_VAMPIRE], per_type[EnemyType::FEMALE_VAMPIRE])
                    << "Vampiros sin pareja en nivel " << static_cast<int>(level);
        }
    }
}

TEST(RoomSpawnTest, RespawnRestartsEnemyIds) {
    Map map = load_test_map();
    Zone* zone = map.find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(zone, nullptr);
    Room room(zone->id(), zone->dungeon_level());

    room.spawn_enemies(*zone);
    room.spawn_enemies(*zone);

    ASSERT_FALSE(room.get_enemies().empty());
    EXPECT_EQ(room.get_enemies().front()->get_id(), 1u);
}

// ============================================================
// PLACE_ENEMY
// ============================================================

TEST_F(RoomTest, PlaceEnemyPutsItAtTheTileCenter) {
    Room room = make_room();

    Enemy* orc = room.place_enemy(*zone, EnemyType::ORC, start);

    ASSERT_NE(orc, nullptr);
    EXPECT_EQ(orc->get_type(), EnemyType::ORC);
    EXPECT_EQ(orc->get_zone_id(), zone->id());
    EXPECT_TRUE(orc->is_alive());
    EXPECT_FLOAT_EQ(orc->position().x, center_of(start).x);
    EXPECT_FLOAT_EQ(orc->position().y, center_of(start).y + (ENEMY_HITBOX.depth * 0.5f));
    ASSERT_EQ(room.get_enemies().size(), 1u);
}

TEST_F(RoomTest, PlaceEnemyGivesDistinctIds) {
    Room room = make_room();

    const Enemy* first = room.place_enemy(*zone, EnemyType::SKELETON, start);
    const Enemy* second = room.place_enemy(*zone, EnemyType::SKELETON, right_of(start, 1));

    EXPECT_NE(first->get_id(), second->get_id());
}

TEST_F(RoomTest, PlacedVampireHasNoPartner) {
    Room room = make_room();
    Enemy* vampire = room.place_enemy(*zone, EnemyType::FEMALE_VAMPIRE, start);

    ASSERT_NE(vampire, nullptr);
    EXPECT_EQ(vampire->get_type(), EnemyType::FEMALE_VAMPIRE);
    EXPECT_EQ(vampire->get_state(), EnemyState::NONE);
}

// ============================================================
// TICK: PERSECUCION Y GOLPES
// ============================================================

TEST_F(RoomTest, SkeletonApproachesAndHurtsPlayer) {
    Room room = make_room();
    const Enemy* skeleton = room.place_enemy(*zone, EnemyType::SKELETON, start);
    const Player& hero = add_player(HERO_ID, right_of(start, 3));
    const float start_distance = distance_sq(skeleton->position(), hero.position());

    run(room, 3.0f);

    EXPECT_LT(distance_sq(skeleton->position(), hero.position()), start_distance);
    EXPECT_LT(hero.get_health(), hero.get_max_health());
}

TEST_F(RoomTest, EnemiesIgnoreUnconsciousPlayers) {
    Room room = make_room();
    const Enemy* skeleton = room.place_enemy(*zone, EnemyType::SKELETON, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    hero.set_energy(0);
    ASSERT_TRUE(hero.is_unconscious());

    run(room, 3.0f);

    EXPECT_EQ(hero.get_health(), hero.get_max_health());
    EXPECT_FLOAT_EQ(skeleton->position().x, center_of(start).x);
}

TEST_F(RoomTest, EnemiesIgnorePlayersInOtherZones) {
    Room room = make_room();
    const Enemy* skeleton = room.place_enemy(*zone, EnemyType::SKELETON, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    hero.set_zone_id(OTHER_ZONE);

    run(room, 3.0f);

    EXPECT_EQ(hero.get_health(), hero.get_max_health());
    EXPECT_FLOAT_EQ(skeleton->position().x, center_of(start).x);
}

TEST_F(RoomTest, EnemiesGoForTheClosestPlayer) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKELETON, start);
    const Player& near = add_player(HERO_ID, right_of(start, 1));
    const Player& far = add_player(SIDEKICK_ID, right_of(start, 5));

    run(room, 2.0f);

    EXPECT_LT(near.get_health(), near.get_max_health());
    EXPECT_EQ(far.get_health(), far.get_max_health());
}

// ============================================================
// ESPADA
// ============================================================

TEST_F(RoomTest, SwordOnEmptyTileMissesAndCostsNothing) {
    Room room = make_room();
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    const uint16_t energy = hero.get_energy();

    EXPECT_FALSE(room.hit_enemy(hero, start, 2).hit_occurred);
    EXPECT_EQ(hero.get_energy(), energy);
}

TEST_F(RoomTest, SwordHurtsEnemyAndCostsEnergy) {
    Room room = make_room();
    const Enemy* skeleton = room.place_enemy(*zone, EnemyType::SKELETON, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    const uint16_t energy = hero.get_energy();
    const uint16_t life = CombatConfig().for_type(EnemyType::SKELETON).life;

    EXPECT_TRUE(room.hit_enemy(hero, start, 2).hit_occurred);

    EXPECT_EQ(skeleton->health_percent(), 100u - (hero.get_damage() * 100u / life));
    EXPECT_EQ(hero.get_energy(), energy - 2);
}

TEST_F(RoomTest, BadlyHurtPlayerHitsForHalf) {
    Room room = make_room();
    const Enemy* healthy_target = room.place_enemy(*zone, EnemyType::SKELETON, start);
    const Enemy* hurt_target = room.place_enemy(*zone, EnemyType::SKELETON, right_of(start, 2));
    Player& hero = add_player(HERO_ID, right_of(start, 1));

    room.hit_enemy(hero, start, 0);
    hero.set_health(hero.get_max_health() / 5);
    room.hit_enemy(hero, right_of(start, 2), 0);

    const uint8_t healthy_loss = 100 - healthy_target->health_percent();
    const uint8_t hurt_loss = 100 - hurt_target->health_percent();
    EXPECT_EQ(hurt_loss * 2, healthy_loss);
}

TEST_F(RoomTest, DeadEnemyCannotBeHitAgain) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKELETON, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));

    kill_with_sword(room, hero, start);

    EXPECT_FALSE(room.hit_enemy(hero, start, 0).hit_occurred);
}

TEST_F(RoomTest, SwordDoesNotHurtSkull) {
    Room room = make_room();
    const Enemy* skull = room.place_enemy(*zone, EnemyType::SKULL, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));

    EXPECT_TRUE(room.hit_enemy(hero, start, 0).hit_occurred);
    EXPECT_TRUE(skull->is_alive());
    EXPECT_EQ(skull->health_percent(), 100u);
}

TEST_F(RoomTest, KillingEnemiesGivesGold) {
    Room room = make_room();
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    const uint32_t gold = hero.get_gold();

    for (int i = 0; i < DROP_TRIALS && hero.get_gold() == gold; ++i) {
        room.place_enemy(*zone, EnemyType::SKELETON, start);
        kill_with_sword(room, hero, start);
    }

    EXPECT_GT(hero.get_gold(), gold);
}

TEST_F(RoomTest, KillingOrcsGivesSilverToInventory) {
    Room room = make_room();
    Player& hero = add_player(HERO_ID, right_of(start, 1));

    for (int i = 0; i < DROP_TRIALS && count_item(hero, ItemType::SILVER) == 0; ++i) {
        room.place_enemy(*zone, EnemyType::ORC, start);
        kill_with_sword(room, hero, start);
    }

    EXPECT_GT(count_item(hero, ItemType::SILVER), 0u);
}

// ============================================================
// PROYECTILES
// ============================================================

TEST_F(RoomTest, SkullFlameHitsPlayerAndDisappears) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKULL, start);
    const Player& hero = add_player(HERO_ID, right_of(start, 3));
    const uint16_t blue_damage = CombatConfig().for_type(EnemyType::SKULL).damage;

    run(room, TICK_SECONDS);
    ASSERT_EQ(room.get_projectiles().size(), 1u);

    // Antes del segundo disparo: la llama mas lenta tarda un segundo en llegar.
    run(room, 1.2f);

    const uint16_t lost = hero.get_max_health() - hero.get_health();
    EXPECT_TRUE(lost == blue_damage || lost == blue_damage * 2) << "Perdio " << lost;
    EXPECT_TRUE(room.get_projectiles().empty());
}

TEST_F(RoomTest, FlamePassesThroughUnconsciousPlayer) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKULL, start);
    Player& fallen = add_player(SIDEKICK_ID, right_of(start, 2));
    fallen.set_energy(0);
    const Player& hero = add_player(HERO_ID, right_of(start, 4));

    run(room, 1.5f);

    EXPECT_EQ(fallen.get_health(), fallen.get_max_health());
    EXPECT_LT(hero.get_health(), hero.get_max_health());
}

TEST_F(RoomTest, FlameDisappearsAgainstWalls) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKULL, start);
    Player& hero = add_player(HERO_ID, right_of(start, 3));

    run(room, TICK_SECONDS);
    ASSERT_EQ(room.get_projectiles().size(), 1u);

    // Sin presa la calavera no vuelve a tirar: la llama sigue sola hasta chocar.
    hero.set_zone_id(OTHER_ZONE);
    run(room, 20.0f);

    EXPECT_TRUE(room.get_projectiles().empty());
    EXPECT_EQ(hero.get_health(), hero.get_max_health());
}

// ============================================================
// SANGRE
// ============================================================

TEST_F(RoomTest, BadlyHurtPlayerRevivesDeadVampire) {
    Room room = make_room();
    Enemy* vampire = room.place_enemy(*zone, EnemyType::MALE_VAMPIRE, right_of(start, 6));
    vampire->take_damage(LETHAL_DAMAGE, HERO_ID, gen);
    room.place_enemy(*zone, EnemyType::SKELETON, start);
    Player& hero = add_player(HERO_ID, right_of(start, 1));
    // Un golpe del esqueleto lo deja debajo del 20%.
    hero.set_health(hero.get_max_health() / 5 + 1);

    run(room, CombatConfig().for_type(EnemyType::MALE_VAMPIRE).revive_delay + 1.0f);

    EXPECT_TRUE(vampire->is_alive());
}

TEST_F(RoomTest, HealthyPlayerDoesNotSpillBlood) {
    Room room = make_room();
    Enemy* vampire = room.place_enemy(*zone, EnemyType::MALE_VAMPIRE, right_of(start, 6));
    vampire->take_damage(LETHAL_DAMAGE, HERO_ID, gen);
    room.place_enemy(*zone, EnemyType::SKELETON, start);
    const Player& hero = add_player(HERO_ID, right_of(start, 1));

    run(room, CombatConfig().for_type(EnemyType::MALE_VAMPIRE).revive_delay + 1.0f);

    ASSERT_GT(hero.get_health_percent(), 20u);
    EXPECT_FALSE(vampire->is_alive());
}

// ============================================================
// SNAPSHOT Y RESET
// ============================================================

TEST_F(RoomTest, SnapshotHasEnemiesAndFlamesOfTheRoom) {
    Room room = make_room();
    room.place_enemy(*zone, EnemyType::SKULL, start);
    room.place_enemy(*zone, EnemyType::ORC, TilePos{start.x, static_cast<uint16_t>(start.y + 1)});
    add_player(HERO_ID, right_of(start, 4));
    run(room, TICK_SECONDS);

    WorldSnapshot out;
    room.append_entities_to_snapshot(out);

    ASSERT_EQ(out.enemies.size(), 2u);
    EXPECT_NE(out.enemies[0].enemy_id, out.enemies[1].enemy_id);
    for (const EnemySnapshot& enemy: out.enemies) {
        EXPECT_EQ(enemy.zone_id, zone->id());
    }
    ASSERT_EQ(out.projectiles.size(), 1u);
    EXPECT_EQ(out.projectiles[0].zone_id, zone->id());
}

TEST_F(RoomTest, ResetReplacesEnemiesAndClearsFlames) {
    Room room = make_room();
    MineralCatalog catalog;
    room.place_enemy(*zone, EnemyType::SKULL, start);
    // Una pila que el spawn nunca arma: dos enemigos en la misma celda.
    const TilePos pile = right_of(start, 6);
    room.place_enemy(*zone, EnemyType::SKELETON, pile);
    room.place_enemy(*zone, EnemyType::SKELETON, pile);
    add_player(HERO_ID, right_of(start, 3));
    run(room, TICK_SECONDS);
    ASSERT_FALSE(room.get_projectiles().empty());

    room.reset_room_contents(*zone, catalog, 5);

    EXPECT_TRUE(room.get_projectiles().empty());
    int in_pile = 0;
    for (const auto& enemy: room.get_enemies()) {
        // cppcheck-suppress useStlAlgorithm
        in_pile += tile_of(enemy->position()) == pile ? 1 : 0;
    }
    EXPECT_LE(in_pile, 1);
}

TEST_F(RoomTest, SnapshotIncludesMineralsAndExcludesDestroyedRocks) {
    Room room = make_room();
    MineralCatalog catalog;
    room.spawn_minerals(*zone, catalog, 3);

    WorldSnapshot out;
    room.append_entities_to_snapshot(out);
    EXPECT_EQ(out.minerals.size(), 3u);
    for (std::size_t index = 0; index < out.minerals.size(); ++index) {
        EXPECT_EQ(out.minerals[index].zone_id, zone->id());
    }

    const TilePos rock_position = room.get_rocks()[0].get_position();
    Player& hero = add_player(HERO_ID, start);
    GameEventLog events;
    while (room.hit_rock(hero, *zone, rock_position, catalog, events, 0)) {}

    WorldSnapshot out_after_destruction;
    room.append_entities_to_snapshot(out_after_destruction);
    EXPECT_EQ(out_after_destruction.minerals.size(), 2u);
}

// ============================================================
// TRAMPAS DEL EDITOR
// ============================================================

TEST(RoomTrapTest, LoadEditorHintsLoadsSpikesAndDirectionalFlamethrowers) {
    Zone zone(10, ZoneType::DUNGEON, 1, 7, 7);
    std::vector<Tile> palette = {
            Tile{"floor", TileLayer::BACKGROUND, false, "", ".."},
            Tile{"wall", TileLayer::WALL, true, "", "WW"},
    };
    zone.set_palette(palette);
    // Paredes finas (con piso a ambos lados) para verificar que la dirección sale del label.
    zone.set_tile(2, 1, TileLayer::WALL, 1);  // dispara DOWN -> (2, 2)
    zone.set_tile(4, 3, TileLayer::WALL, 1);  // dispara UP -> (4, 2)
    zone.set_tile(1, 4, TileLayer::WALL, 1);  // dispara RIGHT -> (2, 4)
    zone.set_tile(5, 4, TileLayer::WALL, 1);  // dispara LEFT -> (4, 4)

    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 3.5f, 5.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 2.5f, 1.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 4.5f, 3.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_UP_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 1.5f, 4.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_RIGHT_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 5.5f, 4.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_LEFT_LABEL, ""});

    Map map("test");
    map.set_palette(palette);
    map.add_zone(std::move(zone));
    const Zone* added = map.find_zone(10);
    ASSERT_NE(added, nullptr);

    Room room(added->id(), added->dungeon_level());
    room.load_editor_hints(map, *added);

    ASSERT_EQ(room.get_traps().size(), 5u);

    EXPECT_EQ(room.get_traps()[0].type, TrapType::SPIKES);
    EXPECT_EQ(room.get_traps()[0].tile, TilePos(3, 5));
    EXPECT_EQ(room.get_traps()[0].facing, Direction::NONE);

    EXPECT_EQ(room.get_traps()[1].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[1].tile, TilePos(2, 2));
    EXPECT_EQ(room.get_traps()[1].facing, Direction::DOWN);

    EXPECT_EQ(room.get_traps()[2].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[2].tile, TilePos(4, 2));
    EXPECT_EQ(room.get_traps()[2].facing, Direction::UP);

    EXPECT_EQ(room.get_traps()[3].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[3].tile, TilePos(2, 4));
    EXPECT_EQ(room.get_traps()[3].facing, Direction::RIGHT);

    EXPECT_EQ(room.get_traps()[4].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[4].tile, TilePos(4, 4));
    EXPECT_EQ(room.get_traps()[4].facing, Direction::LEFT);
}

TEST(RoomTrapTest, LoadEditorHintsRejectsInvalidOrReservedTraps) {
    Zone zone(10, ZoneType::DUNGEON, 1, 6, 6);
    std::vector<Tile> palette = {
            Tile{"floor", TileLayer::BACKGROUND, false, "", ".."},
            Tile{"wall", TileLayer::WALL, true, "", "WW"},
    };
    zone.set_palette(palette);
    zone.set_tile(0, 0, TileLayer::WALL, 1);
    zone.set_tile(1, 0, TileLayer::WALL, 1);
    zone.set_tile(0, 1, TileLayer::WALL, 1);
    zone.set_tile(3, 0, TileLayer::WALL, 1);

    // Portal next en (5, 5): reserva (5, 5), (4, 5) y (5, 4).
    zone.add_entity(
            EntitySpawn{EntityKind::PORTAL, 5.5f, 5.5f, 11, 1.5f, 1.5f, PORTAL_NEXT_LABEL, ""});
    // Cofre en (3, 1): bloquea la llama del lanzallamas en (3, 0) hacia DOWN.
    zone.add_entity(EntitySpawn{EntityKind::CHEST, 3.5f, 1.5f, 0, 0.0f, 0.0f, CHEST_LABEL, ""});

    // Pinches en celda reservada (vecina de portal next) -> descartado.
    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 4.5f, 5.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    // Lanzallamas en (0, 0) apuntando RIGHT hacia pared (1, 0) -> descartado.
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 0.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_RIGHT_LABEL, ""});
    // Lanzallamas sin dirección -> descartado.
    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 1.5f, 0.5f, 0, 0.0f, 0.0f, TRAP_FLAMETHROWER_LABEL, ""});
    // Lanzallamas en (3, 0) disparando sobre cofre en (3, 1) -> descartado.
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 3.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});
    // Dos pinches en la misma celda (1, 1) -> solo queda uno.
    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 1.5f, 1.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 1.5f, 1.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    // Dos lanzallamas en la misma pared (1, 0) -> solo queda uno; además pega en (1, 1) junto con
    // los pinches.
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 1.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 1.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});
    // Segundo lanzallamas en la esquina (0, 1) apuntando RIGHT a la misma celda (1, 1) ->
    // permitido.
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 0.5f, 1.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_RIGHT_LABEL, ""});

    Map map("test");
    map.set_palette(palette);
    map.add_zone(std::move(zone));
    const Zone* added = map.find_zone(10);
    ASSERT_NE(added, nullptr);

    Room room(added->id(), added->dungeon_level());
    room.load_editor_hints(map, *added);

    ASSERT_EQ(room.get_traps().size(), 3u);
    EXPECT_EQ(room.get_traps()[0].type, TrapType::SPIKES);
    EXPECT_EQ(room.get_traps()[0].tile, TilePos(1, 1));
    EXPECT_EQ(room.get_traps()[1].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[1].tile, TilePos(1, 1));
    EXPECT_EQ(room.get_traps()[1].facing, Direction::DOWN);
    EXPECT_EQ(room.get_traps()[2].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(room.get_traps()[2].tile, TilePos(1, 1));
    EXPECT_EQ(room.get_traps()[2].facing, Direction::RIGHT);
}

TEST(RoomTrapTest, ResetKeepsEditorTrapsAndClearsDynamicState) {
    Zone zone(10, ZoneType::DUNGEON, 1, 6, 6);
    std::vector<Tile> palette = {
            Tile{"floor", TileLayer::BACKGROUND, false, "", ".."},
            Tile{"wall", TileLayer::WALL, true, "", "WW"},
    };
    zone.set_palette(palette);
    zone.set_tile(2, 0, TileLayer::WALL, 1);

    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 4.5f, 3.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 2.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});

    Map map("test");
    map.set_palette(palette);
    map.add_zone(std::move(zone));
    Zone* added = map.find_zone(10);
    ASSERT_NE(added, nullptr);

    CombatConfig config;
    config.trap_inactive_duration = 0.2f;
    config.trap_active_duration = 2.0f;
    config.trap_damage_interval = 1.0f;

    Room room(added->id(), added->dungeon_level(), config);
    room.load_editor_hints(map, *added);
    ASSERT_EQ(room.get_traps().size(), 2u);

    const std::vector<Trap> initial_traps = room.get_traps();

    PlayerRegistry players;
    players.add(Player(HERO_ID, "hero", PlayerAppearance{}, added->id(), center_of(TilePos(4, 3))));
    MovementSystem movement;
    std::vector<const Body*> obstacles;

    // Avanza lo suficiente para activar los pinches y registrar cooldown de daño al jugador.
    for (int i = 0; i < 10; ++i) {
        room.advance_simulation(TICK_SECONDS, *added, players, obstacles, movement);
    }
    EXPECT_TRUE(room.get_traps()[0].active);
    EXPECT_FALSE(room.get_traps()[0].player_cooldowns.empty());

    MineralCatalog catalog;
    room.reset_room_contents(*added, catalog, 3);

    ASSERT_EQ(room.get_traps().size(), initial_traps.size());
    for (std::size_t i = 0; i < initial_traps.size(); ++i) {
        EXPECT_EQ(room.get_traps()[i].id, initial_traps[i].id);
        EXPECT_EQ(room.get_traps()[i].type, initial_traps[i].type);
        EXPECT_EQ(room.get_traps()[i].tile, initial_traps[i].tile);
        EXPECT_EQ(room.get_traps()[i].facing, initial_traps[i].facing);
        EXPECT_FALSE(room.get_traps()[i].active);
        EXPECT_TRUE(room.get_traps()[i].player_cooldowns.empty());
    }
}

TEST(RoomTrapTest, MineralsAndEnemiesAvoidTrapDamageTiles) {
    Zone zone(10, ZoneType::DUNGEON, 1, 5, 5);
    std::vector<Tile> palette = {
            Tile{"floor", TileLayer::BACKGROUND, false, "", ".."},
            Tile{"wall", TileLayer::WALL, true, "", "WW"},
    };
    zone.set_palette(palette);
    zone.set_tile(2, 0, TileLayer::WALL, 1);

    zone.add_entity(
            EntitySpawn{EntityKind::TRAP, 1.5f, 1.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
    zone.add_entity(EntitySpawn{EntityKind::TRAP, 2.5f, 0.5f, 0, 0.0f, 0.0f,
                                TRAP_FLAMETHROWER_DOWN_LABEL, ""});

    Map map("test");
    map.set_palette(palette);
    map.add_zone(std::move(zone));
    Zone* added = map.find_zone(10);
    ASSERT_NE(added, nullptr);

    Room room(added->id(), added->dungeon_level());
    room.load_editor_hints(map, *added);

    std::set<TilePos> trap_tiles;
    for (const Trap& trap: room.get_traps()) {
        trap_tiles.insert(trap.tile);
    }
    ASSERT_EQ(trap_tiles.size(), 2u);

    MineralCatalog catalog;
    for (int i = 0; i < 20; ++i) {
        room.spawn_minerals(*added, catalog, 25);
        for (const MineralRock& rock: room.get_rocks()) {
            EXPECT_EQ(trap_tiles.count(rock.get_position()), 0u);
        }
        room.clear_minerals(*added);

        room.spawn_enemies(*added);
        for (const auto& enemy: room.get_enemies()) {
            EXPECT_EQ(trap_tiles.count(tile_of(enemy->position())), 0u);
        }
    }
}

TEST_F(RoomTest, HittingARockRecordsRockHitEvent) {
    Room room = make_room();
    MineralCatalog catalog;
    room.spawn_minerals(*zone, catalog, 20);

    std::size_t rock_index = room.get_rocks().size();
    for (std::size_t index = 0; index < room.get_rocks().size(); ++index) {
        if (room.get_rocks()[index].get_hits_remaining() > 1) {
            rock_index = index;
            break;
        }
    }
    ASSERT_LT(rock_index, room.get_rocks().size());

    const MineralRock& rock = room.get_rocks()[rock_index];
    Player& hero = add_player(HERO_ID, start);
    GameEventLog events;

    ASSERT_TRUE(room.hit_rock(hero, *zone, rock.get_position(), catalog, events, 0));
    const std::vector<GameEvent> recorded = events.take();

    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::ROCK_HIT);
    EXPECT_EQ(recorded[0].actor_id, HERO_ID);
    EXPECT_EQ(recorded[0].zone_id, zone->id());
    EXPECT_EQ(recorded[0].tile_x, rock.get_position().x);
    EXPECT_EQ(recorded[0].tile_y, rock.get_position().y);
}

TEST_F(RoomTest, BreakingARockRecordsRockBrokenEvent) {
    Room room = make_room();
    MineralCatalog catalog;
    room.spawn_minerals(*zone, catalog, 1);
    ASSERT_FALSE(room.get_rocks().empty());

    const TilePos rock_position = room.get_rocks()[0].get_position();
    Player& hero = add_player(HERO_ID, start);
    GameEventLog events;

    while (room.hit_rock(hero, *zone, rock_position, catalog, events, 0)) {
        const std::vector<GameEvent> recorded = events.take();
        ASSERT_EQ(recorded.size(), 1u);

        if (room.get_rocks()[0].is_destroyed()) {
            EXPECT_EQ(recorded[0].type, GameEventType::ROCK_BROKEN);
            break;
        }
        EXPECT_EQ(recorded[0].type, GameEventType::ROCK_HIT);
    }

    EXPECT_TRUE(room.get_rocks()[0].is_destroyed());
}

TEST_F(RoomTest, HittingAnEmptyTileRecordsNoEvent) {
    Room room = make_room();
    MineralCatalog catalog;
    room.spawn_minerals(*zone, catalog, 1);

    TilePos empty_tile{0, 0};
    bool found_empty_tile = false;
    for (uint16_t y = 0; y < zone->height() && !found_empty_tile; ++y) {
        for (uint16_t x = 0; x < zone->width() && !found_empty_tile; ++x) {
            bool has_rock = false;
            // cppcheck-suppress useStlAlgorithm
            for (const MineralRock& rock: room.get_rocks()) {
                // cppcheck-suppress useStlAlgorithm
                if (!rock.is_destroyed() && rock.get_position() == TilePos{x, y}) {
                    has_rock = true;
                    break;
                }
            }
            if (!has_rock) {
                empty_tile = TilePos{x, y};
                found_empty_tile = true;
            }
        }
    }
    ASSERT_TRUE(found_empty_tile);

    Player& hero = add_player(HERO_ID, start);
    GameEventLog events;

    EXPECT_FALSE(room.hit_rock(hero, *zone, empty_tile, catalog, events, 0));
    EXPECT_TRUE(events.take().empty());
}
