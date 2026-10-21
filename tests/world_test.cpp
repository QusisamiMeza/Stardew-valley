#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "game/player.h"
#include "game/world.h"
#include "game/utils/position.h"
#include "map/map.h"
#include "map/map_parser.h"

// Tests de la logica del mundo (sin red ni threads): colision contra tiles,
// portales con latch y cambio de mapa. Usan el mapa de ejemplo, cuya
// geometria (bordes de arboles, portal granja<->pueblo enfrentado en el
// mismo tile de llegada, muro del centro comunitario) esta verificada en
// map_test.cpp.
class WorldTest : public ::testing::Test {
protected:
    MapParser parser;

    Map load_default_map() {
        return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
    }

    // Mundo con un solo jugador (id 1, "ana") spawneando en el SPAWN_POINT
    // de la granja (8.5, 8.5).
    World make_world() {
        World world(load_default_map());
        world.add_player(1, "ana");
        return world;
    }

    // Mantiene una direccion de movimiento durante `seconds` de juego, en
    // ticks de 16 ms (los mismos del GameLoop). La duracion se trunca al
    // tick completo mas cercano hacia abajo.
    void walk(World& world, uint32_t id, float dir_x, float dir_y, float seconds) {
        world.apply_command(id, MoveInput{.dir_x = dir_x, .dir_y = dir_y});
        int ticks = static_cast<int>(seconds / 0.016f);
        for (int i = 0; i < ticks; ++i) {
            world.update(0.016f);
        }
    }
};

TEST_F(WorldTest, PlayerSpawnsInFarmSpawnPoint) {
    World world = make_world();

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 0u);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
    EXPECT_FLOAT_EQ(ana->position().y, 8.5f);
}

// El borde de la granja es arbol (solido) y fuera de la grilla tambien
// cuenta como solido: el jugador se frena contra el borde sin atravesarlo.
TEST_F(WorldTest, PlayerDoesNotCrossSolidBorder) {
    World world = make_world();

    walk(world, 1, 0.0f, -1.0f, 5.0f);  // sube durante 5 s de juego

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().y, 1.0f);   // se frena en la fila 1, no cruza
    EXPECT_LT(ana->position().y, 2.0f);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
}

// Diagonal contra el borde izquierdo: la X se frena contra los arboles pero
// la Y sigue avanzando (el movimiento es por eje, asi que desliza).
TEST_F(WorldTest, PlayerSlidesAlongSolidWall) {
    World world = make_world();

    walk(world, 1, -1.0f, 1.0f, 3.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().x, 1.0f);
    EXPECT_LT(ana->position().x, 2.0f);
    EXPECT_GT(ana->position().y, 10.0f);  // siguiendo hacia abajo pese al choque en X
}

// El portal de la granja baja al pueblo y el de vuelta del pueblo esta
// enfrentado en el mismo tile de llegada: el latch evita el rebote y el
// jugador queda en el pueblo hasta que se mueva.
TEST_F(WorldTest, PortalTeleportsToTownWithoutBouncingBack) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);  // baja hasta el portal (8.5, 14.0)

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 1u);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    // Con la direccion de bajada aun puesta, se desliza hasta el muro del
    // centro comunitario (fila 3) y se frena justo antes de entrar.
    EXPECT_GE(ana->position().y, 2.5f);
    EXPECT_LT(ana->position().y, 3.0f);

    // Sigue quieto un rato mas: no rebota a la granja.
    walk(world, 1, 0.0f, 0.0f, 2.0f);
    EXPECT_EQ(ana->zone_id(), 1u);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    EXPECT_LT(ana->position().y, 3.0f);
}

// Ruta completa pueblo -> mazmorra: hay que rodear el muro del centro
// comunitario. El portal de la mazmorra tambien esta enfrentado a su llegada
// (el latch otra vez), y el jugador queda pegado al borde del nivel.
TEST_F(WorldTest, PortalFromTownToDungeon) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);   // granja -> pueblo
    walk(world, 1, 1.0f, 0.0f, 1.0f);   // rodea el muro por la derecha
    walk(world, 1, 0.0f, 1.0f, 2.3f);   // baja hasta la fila del portal
    walk(world, 1, -1.0f, 0.0f, 1.0f);  // izquierda hasta el portal (6.5, 10.5)

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 2u);  // nivel 1 de la mazmorra
    EXPECT_FLOAT_EQ(ana->position().y, 1.5f);
    // Queda dentro del tile de llegada, pegado al borde solido del nivel.
    EXPECT_GE(ana->position().x, 1.0f);
    EXPECT_LT(ana->position().x, 1.6f);

    // Sin latch, el portal de vuelta de la mazmorra (mismo tile de llegada)
    // lo mandaria al pueblo en el siguiente tick.
    walk(world, 1, 0.0f, 0.0f, 1.0f);
    EXPECT_EQ(ana->zone_id(), 2u);
}

TEST_F(WorldTest, SetMapIsIgnoredWithPlayersInside) {
    World world = make_world();
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_FALSE(world.set_map(other));

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 0u);  // sigue en la granja original
}

TEST_F(WorldTest, SetMapReplacesEmptyWorldMap) {
    World world(load_default_map());
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_TRUE(world.set_map(other));
    EXPECT_EQ(world.player_count(), 0u);
}
