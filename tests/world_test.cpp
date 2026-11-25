#include "game/world.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/crop.h"
#include "game/game_limits.h"
#include "game/game_loop_delegate.h"
#include "game/player.h"
#include "game/social/chat_manager.h"
#include "game/utils/position.h"
#include "game/utils/tile_pos.h"
#include "map/entity_spawn.h"
#include "map/map.h"
#include "map/map_parser.h"
#include "map/zone.h"

#include "default_map_zones.h"

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

namespace {

uint32_t count_inventory_item(const Player& player, ItemType type) {
    uint32_t total = 0;
    for (const InventorySlot& slot: player.to_inventory().slots) {
        // cppcheck-suppress useStlAlgorithm
        if (slot.type == type) {
            // cppcheck-suppress useStlAlgorithm
            total += slot.quantity;
        }
    }
    return total;
}

// El INTERACT apunta a una celda, igual que el USE_TOOL. Se manda el centro,
// que es donde cae el click del cliente.
Action interact_action(TilePos tile) {
    return Action{.type = ActionType::INTERACT,
                  .target_x = static_cast<float>(tile.x) + 0.5f,
                  .target_y = static_cast<float>(tile.y) + 0.5f,
                  .target_entity_id = 0,
                  .item_slot = 0};
}

// Celdas estándar de prueba para los animales en el granero.
const TilePos FIRST_COW_TILE{2, 2};
const TilePos SECOND_COW_TILE{3, 2};
const TilePos FIRST_HEN_TILE{2, 3};

// Las semillas entran despues de las herramientas: slot 4 es la frutilla, que
// es la primera de all_crops().
const uint8_t STRAWBERRY_SEED_SLOT = 4;
const uint8_t HOE_SLOT = 2;


class TestChatDelegate: public GameLoopDelegate {
public:
    std::vector<ChatMessage> delivered;
    std::vector<ChatMessage> broadcasted;

    void broadcast(const WorldSnapshot&) override {}
    void broadcast_events(const GameEvents&) override {}
    void respond_join(uint32_t, JoinStatus, const std::string&, const std::string&) override {}
    void send_inventory(uint32_t, const Inventory&) override {}
    void deliver_chat(uint32_t, const ChatMessage& message) override {
        delivered.push_back(message);
    }
    void broadcast_chat(const ChatMessage& message) override { broadcasted.push_back(message); }
    void broadcast_community_center_status(const CommunityCenterStatus&) override {}
    void send_community_center_status(uint32_t, const CommunityCenterStatus&) override {}
    bool enable_multiplayer(uint32_t) override { return false; }
    std::size_t connected_client_count() override { return 1; }
    void on_tick() override {}
    void send_chest_contents(uint32_t, const ChestContents&) override {}
};
}  // namespace

class WorldTest: public ::testing::Test {
protected:
    // Vive mas que cada World del test: World guarda una referencia.
    GameEventLog event_log;
    MapParser parser;

    Map load_default_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

    World make_world() {
        World world(load_default_map(), event_log);
        world.add_player(1, "ana");
        return std::move(world);
    }

    void expect_appearance_eq(const PlayerAppearance& actual, const PlayerAppearance& expected) {
        EXPECT_EQ(actual.hat, expected.hat);
        EXPECT_EQ(actual.hair, expected.hair);
        EXPECT_EQ(actual.shirt, expected.shirt);
        EXPECT_EQ(actual.pants, expected.pants);
    }

    // Las STARTING_TOOLS entran en orden: pico, regadera, pala, espada. El
    // slot equipado arranca en 0, asi que para arar hay que pasar a la pala.
    void equip(World& world, uint32_t id, uint8_t slot) {
        world.apply_action(id, Action{.type = ActionType::SELECT_SLOT,
                                      .target_x = 0.0f,
                                      .target_y = 0.0f,
                                      .target_entity_id = 0,
                                      .item_slot = slot});
    }

    // Inicia la animación de herramienta sin esperar a que el efecto se aplique.
    // Útil para verificar el estado de animación sin avanzar el tiempo.

    TilePos facing_tile(const World& world, uint32_t id) const {
        const Player* player = world.player(id);
        // Hay tests que mandan acciones de un id inexistente: la celda da igual
        // porque apply_action descarta la accion, pero no se puede derefenciar.
        if (player == nullptr) {
            return TilePos{0, 0};
        }
        const Position pos = player->position();
        uint16_t x = tile_coord(pos.x);
        uint16_t y = tile_coord(pos.y);
        switch (player->get_body().facing) {
            case Direction::UP:
                y -= 1;
                break;
            case Direction::DOWN:
                y += 1;
                break;
            case Direction::LEFT:
                x -= 1;
                break;
            case Direction::RIGHT:
                x += 1;
                break;
            case Direction::NONE:
                break;
        }
        return TilePos{x, y};
    }

    void start_use_tool(World& world, uint32_t id, std::optional<TilePos> tile = std::nullopt) {
        const TilePos target = tile.value_or(facing_tile(world, id));
        // El centro de la celda: es donde cae el click del cliente.
        world.apply_action(id, Action{.type = ActionType::USE_TOOL,
                                      .target_x = static_cast<float>(target.x) + 0.5f,
                                      .target_y = static_cast<float>(target.y) + 0.5f,
                                      .target_entity_id = 0,
                                      .item_slot = 0});
    }

    // Inicia la animación y avanza el tiempo hasta que el efecto se aplica al
    // mundo (trigger a la mitad de la duración + margen).
    void use_tool(World& world, uint32_t id, std::optional<TilePos> tile = std::nullopt) {
        start_use_tool(world, id, tile);
        world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    }

    // El estado de la granja se mira por el snapshot, igual que hace el
    // GameLoop: el World no expone la Farm.
    // Deja una frutilla lista para cosechar en la celda, pasando por los verbos
    // del World: arar, plantar y cerrar los dias con la granja regada.
    void grow_a_ready_strawberry(World& world, uint32_t id, TilePos tile) {
        equip(world, id, HOE_SLOT);
        use_tool(world, id, tile);
        equip(world, id, STRAWBERRY_SEED_SLOT);
        use_tool(world, id, tile);

        const CropData* strawberry = crop_data(CropType::STRAWBERRY);
        ASSERT_NE(strawberry, nullptr);
        for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
            world.water_all_farm();
            world.advance_day();
        }
        ASSERT_TRUE(world.get_farm().is_ready_to_harvest(tile));

        // advance_day despierta al jugador en su cama adentro de la cabaña.
        // Lo devolvemos a la granja junto al cultivo para probar la interaccion de cosecha.
        Player* player = world.player(id);
        if (player != nullptr) {
            player->set_zone_id(default_map::ZONE_FARM);
            player->set_position(
                    Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) - 0.5f));
        }
    }

    std::vector<TileCropSnapshot> tiles_of(const World& world) {
        WorldSnapshot snapshot;
        world.fill_snapshot(snapshot);
        return snapshot.modified_tiles;
    }

    void walk(World& world, uint32_t id, float dir_x, float dir_y, float seconds) {
        world.apply_move_input(id, MoveInput{.dir_x = dir_x, .dir_y = dir_y});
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
    EXPECT_EQ(ana->zone_id(), default_map::ZONE_FARM);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
    EXPECT_FLOAT_EQ(ana->position().y, 8.5f);
}

TEST_F(WorldTest, PlayerDoesNotCrossSolidBorder) {
    World world = make_world();

    walk(world, 1, 0.0f, -1.0f, 5.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().y, 1.0f);
    EXPECT_LT(ana->position().y, 2.0f);
    EXPECT_FLOAT_EQ(ana->position().x, 8.5f);
}

TEST_F(WorldTest, PlayerSlidesAlongSolidWall) {
    World world = make_world();

    walk(world, 1, -1.0f, 1.0f, 3.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_GE(ana->position().x, 1.0f);
    EXPECT_LT(ana->position().x, 2.0f);
    EXPECT_GT(ana->position().y, 10.0f);
}

TEST_F(WorldTest, PortalTeleportsToTownWithoutBouncingBack) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), default_map::ZONE_TOWN);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    EXPECT_GE(ana->position().y, 2.5f);
    EXPECT_LT(ana->position().y, 3.0f);

    walk(world, 1, 0.0f, 0.0f, 2.0f);
    EXPECT_EQ(ana->zone_id(), default_map::ZONE_TOWN);
    EXPECT_FLOAT_EQ(ana->position().x, 6.5f);
    EXPECT_LT(ana->position().y, 3.0f);
}

TEST_F(WorldTest, PortalFromTownToDungeon) {
    World world = make_world();

    walk(world, 1, 0.0f, 1.0f, 4.0f);
    walk(world, 1, 1.0f, 0.0f, 1.0f);
    walk(world, 1, 0.0f, 1.0f, 2.3f);
    walk(world, 1, -1.0f, 0.0f, 1.0f);

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), default_map::ZONE_DUNGEON_ENTRANCE);
    EXPECT_FLOAT_EQ(ana->position().y, 1.5f);
    EXPECT_GE(ana->position().x, 2.0f);
    EXPECT_LT(ana->position().x, 2.6f);

    walk(world, 1, 0.0f, 0.0f, 1.0f);
    EXPECT_EQ(ana->zone_id(), default_map::ZONE_DUNGEON_ENTRANCE);
}

TEST_F(WorldTest, SetMapIsIgnoredWithPlayersInside) {
    World world = make_world();
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_FALSE(world.set_map(other));

    const Player* ana = world.player(1);
    ASSERT_NE(ana, nullptr);
    EXPECT_EQ(ana->zone_id(), 0u);
}

TEST_F(WorldTest, SetMapReplacesEmptyWorldMap) {
    World world(load_default_map(), event_log);
    Map other("otro");
    other.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    EXPECT_TRUE(world.set_map(other));
    EXPECT_EQ(world.player_count(), 0u);
}

// El jugador arranca con las STARTING_TOOLS en los primeros slots, asi que
// seleccionar el slot 1 equipa la regadera.
TEST_F(WorldTest, SelectSlotChangesEquippedItem) {
    World world = make_world();

    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::PICKAXE));

    world.apply_action(1, Action{.type = ActionType::SELECT_SLOT,
                                 .target_x = 0.0f,
                                 .target_y = 0.0f,
                                 .target_entity_id = 0,
                                 .item_slot = 1});

    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::WATERING_CAN));
}

// Un slot vacio es una seleccion valida: el jugador queda con las manos vacias.
TEST_F(WorldTest, SelectEmptySlotLeavesPlayerWithNoItem) {
    World world = make_world();

    world.apply_action(1, Action{.type = ActionType::SELECT_SLOT,
                                 .target_x = 0.0f,
                                 .target_y = 0.0f,
                                 .target_entity_id = 0,
                                 .item_slot = 8});

    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::NONE));
}

// El indice lo manda el cliente: uno fuera del inventario no cambia nada.
TEST_F(WorldTest, SelectSlotOutOfRangeIsIgnored) {
    World world = make_world();

    world.apply_action(1, Action{.type = ActionType::SELECT_SLOT,
                                 .target_x = 0.0f,
                                 .target_y = 0.0f,
                                 .target_entity_id = 0,
                                 .item_slot = 255});

    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::PICKAXE));
}

TEST_F(WorldTest, ActionFromUnknownPlayerIsIgnored) {
    World world = make_world();

    world.apply_action(99, Action{.type = ActionType::SELECT_SLOT,
                                  .target_x = 0.0f,
                                  .target_y = 0.0f,
                                  .target_entity_id = 0,
                                  .item_slot = 2});

    EXPECT_EQ(world.player_count(), 1u);
    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::PICKAXE));
}

// El jugador spawnea en (8.5, 8.5) mirando hacia abajo, asi que la celda que
// tiene enfrente es la (8, 9), pasto de la granja.
TEST_F(WorldTest, HoeTillsTheTileInFront) {
    World world = make_world();
    equip(world, 1, 2);

    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tiles = tiles_of(world);
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_EQ(tiles[0].tile_x, 8u);
    EXPECT_EQ(tiles[0].tile_y, 9u);
    EXPECT_TRUE(tiles[0].is_tilled);
    EXPECT_FALSE(tiles[0].is_watered);
    EXPECT_EQ(tiles[0].crop_type, CropType::NONE);
    EXPECT_EQ(tiles[0].growth_percent, 0u);
}

// Arar cansa. Con 100 de energia y 2 por golpe queda en 98%.
TEST_F(WorldTest, TillingRecordsSoilTilledEvent) {
    World world = make_world();
    equip(world, 1, HOE_SLOT);
    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    ASSERT_EQ(recorded.size(), 1u);
    const GameEvent& event = recorded[0];
    EXPECT_EQ(event.type, GameEventType::SOIL_TILLED);
    EXPECT_EQ(event.actor_id, 1u);
    EXPECT_EQ(event.zone_id, default_map::ZONE_FARM);
    EXPECT_EQ(event.tile_x, 8u);
    EXPECT_EQ(event.tile_y, 9u);
}

TEST_F(WorldTest, TillingTheSameTileTwiceRecordsOnlyOneEvent) {
    World world = make_world();
    equip(world, 1, HOE_SLOT);
    use_tool(world, 1);

    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

TEST_F(WorldTest, TillingASolidTileRecordsNoEvent) {
    World world = make_world();
    equip(world, 1, HOE_SLOT);
    walk(world, 1, 0.0f, -1.0f, 5.0f);

    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

TEST_F(WorldTest, TillingOutsideTheFarmRecordsNoEvent) {
    World world = make_world();
    equip(world, 1, HOE_SLOT);
    walk(world, 1, 0.0f, 1.0f, 4.0f);
    ASSERT_EQ(world.player(1)->zone_id(), default_map::ZONE_TOWN);

    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

TEST_F(WorldTest, TillingSpendsEnergy) {
    World world = make_world();
    equip(world, 1, 2);
    ASSERT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);

    use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);
}

// La segunda pasada sobre el mismo surco no duplica la celda ni vuelve a cobrar.
TEST_F(WorldTest, TillingTheSameTileTwiceIsFree) {
    World world = make_world();
    equip(world, 1, 2);

    use_tool(world, 1);
    use_tool(world, 1);

    EXPECT_EQ(tiles_of(world).size(), 1u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);
}

// Contra el borde de arboles de la granja: la celda de enfrente es solida, no
// se ara y no se cobra.
TEST_F(WorldTest, HoeDoesNothingAgainstASolidTile) {
    World world = make_world();
    equip(world, 1, 2);
    // Camina hasta el borde de arriba y queda mirando hacia los arboles.
    walk(world, 1, 0.0f, -1.0f, 5.0f);

    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

// La granja es el unico sitio donde se puede tratar el suelo: en el pueblo la
// pala no hace nada.
TEST_F(WorldTest, HoeDoesNothingOutsideTheFarm) {
    World world = make_world();
    equip(world, 1, 2);
    walk(world, 1, 0.0f, 1.0f, 4.0f);
    ASSERT_EQ(world.player(1)->zone_id(), default_map::ZONE_TOWN);

    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

// El pico viene equipado por defecto y todavia no hace nada: no ara.
TEST_F(WorldTest, UsingTheWrongToolDoesNotTill) {
    World world = make_world();

    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

// Solo verifica que la animación se inicia (no que el efecto se aplique).
TEST_F(WorldTest, UseToolSetsActionForTool) {
    World world = make_world();

    start_use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::USE_TOOL));
}

// Las semillas también activan la animación.
TEST_F(WorldTest, UseToolSetsActionForSeed) {
    World world = make_world();
    equip(world, 1, 4);

    start_use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::USE_TOOL));
}

// Un item que no es herramienta no activa la animación.
TEST_F(WorldTest, UseToolWithNonToolDoesNotSetAction) {
    World world = make_world();
    world.player(1)->add_item(ItemType::COAL, 1);
    equip(world, 1, 8);

    start_use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::NONE));
}

// La animación expira sola.
TEST_F(WorldTest, UseToolActionExpires) {
    World world = make_world();
    start_use_tool(world, 1);
    ASSERT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::USE_TOOL));

    world.update(1.0f);

    EXPECT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::NONE));
}

// Un jugador sin energía no puede iniciar la animación.
TEST_F(WorldTest, UnconsciousPlayerDoesNotSetAction) {
    World world = make_world();
    world.player(1)->set_energy(0);

    start_use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::NONE));
}

TEST_F(WorldTest, LosingAllHealthRecordsPlayerFaintedEventOnce) {
    World world = make_world();
    event_log.take();
    const Position position = world.player(1)->position();

    world.player(1)->take_damage(world.player(1)->get_max_health());
    world.player(1)->take_damage(1);

    const std::vector<GameEvent> recorded = event_log.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::PLAYER_FAINTED);
    EXPECT_EQ(recorded[0].actor_id, 1u);
    EXPECT_EQ(recorded[0].zone_id, world.player(1)->zone_id());
    EXPECT_EQ(recorded[0].tile_x, tile_coord(position.x));
    EXPECT_EQ(recorded[0].tile_y, tile_coord(position.y));
}

TEST_F(WorldTest, LosingAllEnergyRecordsPlayerFaintedEvent) {
    World world = make_world();
    event_log.take();

    world.player(1)->spend_energy(world.player(1)->get_max_energy());

    const std::vector<GameEvent> recorded = event_log.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::PLAYER_FAINTED);
}

TEST_F(WorldTest, DamageThatDoesNotKnockOutRecordsNoEvent) {
    World world = make_world();
    event_log.take();

    world.player(1)->take_damage(1);

    EXPECT_TRUE(event_log.take().empty());
}

TEST_F(WorldTest, PlayerLoadedFromSaveAlsoRecordsFainting) {
    World world(load_default_map(), event_log);
    PlayerSave save;
    save.name = "pelusito";
    save.zone_id = default_map::ZONE_FARM;
    save.health_current = 10;
    save.health_max = 10;
    save.energy_current = 10;
    save.energy_max = 10;
    ASSERT_TRUE(world.add_player_from_save(2, save));
    event_log.take();

    world.player(2)->take_damage(10);

    const std::vector<GameEvent> recorded = event_log.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].actor_id, 2u);
}

// El efecto NO se aplica antes del trigger (mitad de la animación).
TEST_F(WorldTest, UseToolEffectNotImmediate) {
    World world = make_world();
    equip(world, 1, 2);  // pala

    start_use_tool(world, 1);
    // Avanzar justo antes del trigger (trigger = 50% de la duración).
    const float just_before = TOOL_ACTION_DURATION_SECONDS * TOOL_ACTION_TRIGGER_RATIO - 0.001f;
    world.update(just_before);

    // La celda todavía no fue arada.
    EXPECT_TRUE(tiles_of(world).empty());
}

// El efecto SÍ se aplica cuando el trigger dispara.
TEST_F(WorldTest, UseToolEffectAtTrigger) {
    World world = make_world();
    equip(world, 1, 2);  // pala

    start_use_tool(world, 1);
    // Avanzar justo después del trigger.
    const float just_after = TOOL_ACTION_DURATION_SECONDS * TOOL_ACTION_TRIGGER_RATIO + 0.001f;
    world.update(just_after);

    // La celda ya fue arada.
    ASSERT_EQ(tiles_of(world).size(), 1u);
    EXPECT_TRUE(tiles_of(world)[0].is_tilled);
}

// Un segundo USE_TOOL mientras la animación está en curso se ignora.
TEST_F(WorldTest, UseToolIgnoredDuringAction) {
    World world = make_world();
    equip(world, 1, 2);  // pala

    start_use_tool(world, 1);
    // Intentar un segundo use_tool antes de que termine la animación.
    start_use_tool(world, 1);
    // Ahora avanzar hasta que el trigger dispare.
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);

    // Solo se aplicó una vez (una sola celda arada).
    EXPECT_EQ(tiles_of(world).size(), 1u);
}

// SELECT_SLOT se ignora mientras hay una animación en curso, para que el slot
// equipado no cambie entre el inicio y el consumo de la semilla.
TEST_F(WorldTest, SelectSlotIgnoredDuringAction) {
    World world = make_world();
    // Slot 0 = pico (herramienta que sí inicia animación).
    start_use_tool(world, 1);
    ASSERT_EQ(world.player(1)->to_snapshot().current_action,
              static_cast<uint8_t>(PlayerAction::USE_TOOL));

    // Intentar cambiar al slot 1 (regadera) mientras la animación corre.
    equip(world, 1, 1);

    // El slot equipado debe seguir siendo el pico (slot 0).
    EXPECT_EQ(world.player(1)->to_snapshot().equipped_item_id,
              static_cast<uint8_t>(ItemType::PICKAXE));
}

// Una accion de un id que no existe no toca la granja.
TEST_F(WorldTest, UseToolFromUnknownPlayerDoesNotTouchTheFarm) {
    World world = make_world();

    use_tool(world, 99);

    EXPECT_TRUE(tiles_of(world).empty());
}

// La regadera es el slot 1. Sobre tierra ya arada la moja y cobra.
TEST_F(WorldTest, WateringCanWetsTilledSoil) {
    World world = make_world();
    equip(world, 1, 2);
    use_tool(world, 1);  // ara la (8, 9)
    ASSERT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);

    equip(world, 1, 1);
    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tiles = tiles_of(world);
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_TRUE(tiles[0].is_tilled);
    EXPECT_TRUE(tiles[0].is_watered);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 96u);
}

TEST_F(WorldTest, WateringTilledSoilRecordsSoilWateredEvent) {
    World world = make_world();
    equip(world, 1, HOE_SLOT);
    use_tool(world, 1);
    equip(world, 1, 1);

    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    ASSERT_EQ(recorded.size(), 1u);
    const GameEvent& event = recorded[0];
    EXPECT_EQ(event.type, GameEventType::SOIL_WATERED);
    EXPECT_EQ(event.actor_id, 1u);
    EXPECT_EQ(event.zone_id, default_map::ZONE_FARM);
    EXPECT_EQ(event.tile_x, 8u);
    EXPECT_EQ(event.tile_y, 9u);
}

// Regar el pasto no existe: sin arar antes, no pasa nada y no se cobra.
TEST_F(WorldTest, WateringCanDoesNothingOnUntilledGround) {
    World world = make_world();
    equip(world, 1, 1);

    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

TEST_F(WorldTest, WateringUntilledGroundRecordsNoEvent) {
    World world = make_world();
    equip(world, 1, 1);

    event_log.take();
    start_use_tool(world, 1);
    world.update(TOOL_ACTION_DURATION_SECONDS + 0.01f);
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

// Regar dos veces la misma celda no vuelve a cansar.
TEST_F(WorldTest, WateringTwiceIsFree) {
    World world = make_world();
    equip(world, 1, 2);
    use_tool(world, 1);
    equip(world, 1, 1);

    use_tool(world, 1);
    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world)[0].is_watered);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 96u);
}

// La clave de la Farm es solo (x, y), SIN zona. Este test ara la misma celda
// que el jugador va a tener enfrente despues, ya parado en el pueblo: sin el
// guard de ZoneType, is_tilled daria true y la regaria desde otra zona.
TEST_F(WorldTest, WateringCanDoesNothingOutsideTheFarm) {
    World world = make_world();

    // Se para en la granja sobre la celda (6, 2) mirando hacia abajo y ara la
    // (6, 3), que es la que va a tener enfrente cuando llegue al pueblo.
    walk(world, 1, -1.0f, 0.0f, 0.571f);
    walk(world, 1, 0.0f, -1.0f, 1.657f);
    walk(world, 1, 0.0f, 1.0f, 0.02f);
    equip(world, 1, 2);
    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tilled = tiles_of(world);
    ASSERT_EQ(tilled.size(), 1u);
    ASSERT_EQ(tilled[0].tile_x, 6u);
    ASSERT_EQ(tilled[0].tile_y, 3u);

    // Al pueblo: el portal de la granja esta en (8.5, 14), asi que primero
    // vuelve a esa columna y despues baja.
    walk(world, 1, 1.0f, 0.0f, 0.571f);
    walk(world, 1, 0.0f, 1.0f, 4.0f);
    ASSERT_EQ(world.player(1)->zone_id(), default_map::ZONE_TOWN);

    equip(world, 1, 1);
    const uint8_t energy_before = world.player(1)->to_snapshot().energy_percent;
    use_tool(world, 1);

    // Mismo (x, y), otra zona: no se riega y no se cobra.
    EXPECT_FALSE(tiles_of(world)[0].is_watered);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, energy_before);
}

// Regar una planta lista no cuesta energia: la accion no hace nada, asi que no
// cansa. Las semillas entran despues de las 4 herramientas, en el orden de la
// tabla de cultivos, asi que la frutilla es el slot 4.
TEST_F(WorldTest, WateringAReadyCropIsFree) {
    World world = make_world();

    equip(world, 1, 2);  // pala
    use_tool(world, 1);
    equip(world, 1, 4);  // semillas de frutilla
    use_tool(world, 1);
    ASSERT_EQ(tiles_of(world)[0].crop_type, CropType::STRAWBERRY);

    // Cuatro dias regados con el cheat: la frutilla queda lista.
    for (int day = 0; day < 4; ++day) {
        world.water_all_farm();
        world.advance_day();
    }
    ASSERT_EQ(tiles_of(world)[0].growth_percent, 100u);

    equip(world, 1, 1);  // regadera
    const uint8_t energy_before = world.player(1)->to_snapshot().energy_percent;
    use_tool(world, 1);

    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, energy_before);
    EXPECT_FALSE(tiles_of(world)[0].is_watered);
}

// El mundo arranca el dia 1 a las 6:00.
TEST_F(WorldTest, StartsAtDayOneAtSixAm) {
    World world = make_world();

    EXPECT_EQ(world.current_day(), 1u);
    EXPECT_EQ(world.game_time_minutes(), 6u * 60u);
    EXPECT_FALSE(world.is_day_ending());
}

// update() avisa del fin del dia una sola vez, en el tick que cruza las 2:00.
TEST_F(WorldTest, UpdateSignalsTheEndOfTheDayOnce) {
    World world = make_world();

    // De a un dia entero por delta: el primero cruza las 2:00.
    ASSERT_TRUE(world.update(DAY_LENGTH_MINUTES * 60.0f).day_ended);
    EXPECT_TRUE(world.is_day_ending());
    EXPECT_EQ(world.game_time_minutes(), 2u * 60u);

    // Ya aviso: no vuelve a avisar ni mueve el reloj.
    EXPECT_FALSE(world.update(DAY_LENGTH_MINUTES * 60.0f).day_ended);
    EXPECT_EQ(world.current_day(), 1u);
}

// advance_day deja el reloj listo para el dia siguiente.
TEST_F(WorldTest, AdvanceDayStartsTheNextDay) {
    World world = make_world();
    ASSERT_TRUE(world.update(DAY_LENGTH_MINUTES * 60.0f).day_ended);

    world.advance_day();

    EXPECT_EQ(world.current_day(), 2u);
    EXPECT_EQ(world.game_time_minutes(), 6u * 60u);
    EXPECT_FALSE(world.is_day_ending());

    // Y vuelve a contar: el dia 2 tambien llega a su fin.
    EXPECT_TRUE(world.update(DAY_LENGTH_MINUTES * 60.0f).day_ended);
}

// El que no se acosto en su cama despierta con la mitad de la vida y la energia.
TEST_F(WorldTest, AdvanceDayWakesPlayersUpAtHalf) {
    World world = make_world();
    world.set_player_health(1, 0);
    world.set_player_energy(1, 0);
    ASSERT_TRUE(world.player(1)->is_unconscious());

    world.advance_day();

    EXPECT_EQ(world.player(1)->to_snapshot().health_percent, 50u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 50u);
    // Y vuelve a poder actuar: su dia nuevo empezo.
    EXPECT_FALSE(world.player(1)->is_unconscious());
}

TEST_F(WorldTest, AdvanceDayWakesPlayerAtFullIfSleepingInBed) {
    World world = make_world();
    world.set_player_health(1, 50);
    world.set_player_energy(1, 50);

    // Mover al jugador a su cama en la casa (slot 0 tiene cama en (5, 2))
    world.player(1)->set_zone_id(default_map::ZONE_HOUSE);
    world.player(1)->set_position(Position(5.5f, 2.5f));

    world.advance_day();

    EXPECT_EQ(world.player(1)->to_snapshot().health_percent, 100u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
    EXPECT_EQ(world.player(1)->zone_id(), default_map::ZONE_HOUSE);
    EXPECT_FLOAT_EQ(world.player(1)->position().x, 5.5f);
    EXPECT_FLOAT_EQ(world.player(1)->position().y, 3.5f);
}

TEST_F(WorldTest, AdvanceDayAdvancesFarmAnimals) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 0, 2.0f, 2.0f, default_map::ZONE_BARN}});

    world.advance_day();

    const std::vector<AnimalSave> saved = world.save_animals();
    ASSERT_EQ(saved.size(), 1u);
    EXPECT_EQ(saved[0].type, AnimalType::COW);
    EXPECT_EQ(saved[0].days_since_product, 1u);
}

TEST_F(WorldTest, AdvanceDayReportsReadyAnimals) {
    World world = make_world();
    world.restore_animals({
            AnimalSave{AnimalType::COW, 1, 2.0f, 2.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::HEN, 0, 2.0f, 3.0f, default_map::ZONE_BARN},
    });

    const WorldDayReport report = world.advance_day();

    EXPECT_EQ(report.animals.ready_cows, 1u);
    EXPECT_EQ(report.animals.ready_hens, 1u);
}

// Si un animal ya estaba listo y no fue ordeñado/cosechado, el día siguiente
// se VUELVE a notificar (comportamiento pedido por el reviewer).
TEST_F(WorldTest, AdvanceDayRenotifiesIfAnimalStillReady) {
    World world = make_world();
    // Vaca ya lista (days_since_product >= production_interval).
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});

    const WorldDayReport report = world.advance_day();

    EXPECT_EQ(report.animals.ready_cows, 1u);
}

// Un animal por pulsacion, que es lo que pide el enunciado: la segunda vaca
// queda lista aunque este al alcance, porque el click eligio una sola celda.
TEST_F(WorldTest, InteractCollectsReadyCowMilkAndChargesEnergyOnce) {
    World world = make_world();
    world.restore_animals({
            AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::COW, 2, 3.0f, 2.0f, default_map::ZONE_BARN},
    });
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    ASSERT_NE(world.get_farm().animal_at(default_map::ZONE_BARN, SECOND_COW_TILE), nullptr)
            << "las dos vacas tienen que caer en celdas distintas";

    world.apply_action(1, interact_action(FIRST_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 1u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);
    ASSERT_EQ(world.get_farm().get_animals().size(), 2u);
    EXPECT_FALSE(world.get_farm().get_animals()[0].is_ready());
    EXPECT_TRUE(world.get_farm().get_animals()[1].is_ready());
}

TEST_F(WorldTest, InteractCollectsReadyHenEggs) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::HEN, 1, 2.0f, 3.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 3.5f));

    world.apply_action(1, interact_action(FIRST_HEN_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::EGG), 1u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);
    EXPECT_FALSE(world.get_farm().get_animals()[0].is_ready());
}

TEST_F(WorldTest, CollectingMilkRecordsMilkCollectedEvent) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    event_log.take();

    world.apply_action(1, interact_action(FIRST_COW_TILE));
    const std::vector<GameEvent> recorded = event_log.take();

    ASSERT_EQ(recorded.size(), 1u);
    const GameEvent& event = recorded[0];
    EXPECT_EQ(event.type, GameEventType::MILK_COLLECTED);
    EXPECT_EQ(event.actor_id, 1u);
    EXPECT_EQ(event.zone_id, default_map::ZONE_BARN);
    EXPECT_EQ(event.tile_x, FIRST_COW_TILE.x);
    EXPECT_EQ(event.tile_y, FIRST_COW_TILE.y);
}

TEST_F(WorldTest, CollectingEggsRecordsEggCollectedEvent) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::HEN, 1, 2.0f, 3.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 3.5f));
    event_log.take();

    world.apply_action(1, interact_action(FIRST_HEN_TILE));
    const std::vector<GameEvent> recorded = event_log.take();

    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::EGG_COLLECTED);
}

TEST_F(WorldTest, CollectingWithAFullInventoryRecordsNoEvent) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    ASSERT_EQ(world.player(1)->add_item(ItemType::GOLD, 1), 0u);
    event_log.take();

    world.apply_action(1, interact_action(FIRST_COW_TILE));
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

TEST_F(WorldTest, InteractDoesNotCollectWhenInventoryIsFull) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    ASSERT_EQ(world.player(1)->add_item(ItemType::GOLD, 1), 0u);

    world.apply_action(1, interact_action(FIRST_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 0u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
    ASSERT_EQ(world.get_farm().get_animals().size(), 1u);
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}

TEST_F(WorldTest, InteractOutsideBarnDoesNotCollect) {
    World world = make_world();
    world.restore_animals({
            AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::COW, 2, 3.0f, 2.0f, default_map::ZONE_BARN},
    });
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);

    const Map town_map = load_default_map();
    const Zone* town = town_map.find_zone(default_map::ZONE_TOWN);
    ASSERT_NE(town, nullptr);
    ASSERT_EQ(town->find_entity_at(EntityKind::NPC, SECOND_COW_TILE.x, SECOND_COW_TILE.y), nullptr)
            << "si alguien mueve un NPC a esta celda, el test deja de probar el guard de zona";

    world.apply_action(1, interact_action(SECOND_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 0u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}

TEST_F(WorldTest, InteractWithAnimalTooFarDoesNotCollectAndDoesNotSpendEnergy) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 6.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(6.5f, 6.5f));

    world.apply_action(1, interact_action(TilePos{6, 2}));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 0u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
    ASSERT_EQ(world.get_farm().get_animals().size(), 1u);
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}

TEST_F(WorldTest, InteractCollectsOnlyFromTargetedCell) {
    World world = make_world();
    world.restore_animals({
            AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::COW, 2, 3.0f, 2.0f, default_map::ZONE_BARN},
    });
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));

    world.apply_action(1, interact_action(FIRST_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 1u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 98u);
    ASSERT_EQ(world.get_farm().get_animals().size(), 2u);
    EXPECT_FALSE(world.get_farm().get_animals()[0].is_ready());
    EXPECT_TRUE(world.get_farm().get_animals()[1].is_ready());
}

TEST_F(WorldTest, RestoreAnimalsIgnoresNonBarnOrInvalidPositions) {
    World world = make_world();
    world.restore_animals({
            AnimalSave{AnimalType::COW, 2, 8.0f, 8.0f, default_map::ZONE_FARM},
            AnimalSave{AnimalType::HEN, 2, 2.0f, 3.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::COW, 2, 0.0f, 0.0f, default_map::ZONE_BARN},
            AnimalSave{AnimalType::HEN, 2, 2.0f, 3.0f, default_map::ZONE_BARN},
    });

    const auto& animals = world.get_farm().get_animals();
    ASSERT_EQ(animals.size(), 1u);
    EXPECT_EQ(animals[0].get_type(), AnimalType::HEN);
    EXPECT_EQ(animals[0].get_position(), (TilePos{2, 3}));
    EXPECT_EQ(animals[0].get_zone_id(), default_map::ZONE_BARN);
}


TEST_F(WorldTest, FindNpcInReachChecksDistanceAndZone) {
    World world(load_default_map(), event_log);
    // Pierre vive en el pueblo: Pierre esta en (3.5, 7.5)
    ASSERT_TRUE(world.add_player(1, "alice"));
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);

    // Cerca de Pierre: (3.5, 6.5) -> distancia = 1.0 <= 2.0
    world.player(1)->set_position(Position{3.5f, 6.5f});
    const EntitySpawn* near_pierre = world.find_npc_in_reach(1, "pierre", 2.0f);
    ASSERT_NE(near_pierre, nullptr);
    EXPECT_EQ(near_pierre->label, "pierre");

    // Lejos de Pierre: (10.0, 10.0) -> distancia > 2.0
    world.player(1)->set_position(Position{10.0f, 10.0f});
    EXPECT_EQ(world.find_npc_in_reach(1, "pierre", 2.0f), nullptr);

    // En otra zona (ZONE_FARM), aunque las coordenadas coincidan
    world.player(1)->set_zone_id(default_map::ZONE_FARM);
    world.player(1)->set_position(Position{3.5f, 6.5f});
    EXPECT_EQ(world.find_npc_in_reach(1, "pierre", 2.0f), nullptr);
}

TEST_F(WorldTest, ChatNpcCommandRequiresProximityToBuy) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    // El oro inicial es aleatorio, asi que lo que se verifica es si Pierre cobro
    // o no, no un monto absoluto.
    const uint32_t gold_before = world.player(1)->get_gold();

    // Jugador en la granja (ZONE_FARM), Pierre esta en el pueblo (ZONE_TOWN)
    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "@pierre",
                        .message = "/comprar papa 1"};
    chat.handle(1, buy_cmd);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(delegate.delivered[0].message.find("Estas demasiado lejos"), std::string::npos)
            << "Actual: " << delegate.delivered[0].message;
    EXPECT_EQ(world.player(1)->get_gold(), gold_before);

    // Movemos al jugador al pueblo (ZONE_TOWN) junto a Pierre (3.5, 7.5)
    delegate.delivered.clear();
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});

    chat.handle(1, buy_cmd);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(delegate.delivered[0].message.find("Compraste"), std::string::npos);
    EXPECT_LT(world.player(1)->get_gold(), gold_before);
}

TEST_F(WorldTest, ChatNpcCommandWithoutTargetUsesNearbyMerchant) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    const uint32_t gold_before = world.player(1)->get_gold();

    // Jugador en el pueblo (ZONE_TOWN) junto a Pierre (3.5, 7.5)
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});

    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "",
                        .message = "/comprar papa 1"};

    chat.handle(1, buy_cmd);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(delegate.delivered[0].message.find("Compraste"), std::string::npos);
    EXPECT_LT(world.player(1)->get_gold(), gold_before);
}

TEST_F(WorldTest, SuccessfulMerchantCommandSpendsEnergy) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    config.player.merchant_energy_cost = 3;
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});
    const uint16_t energy_before = world.player(1)->get_energy();

    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "@pierre",
                        .message = "/comprar papa 1"};
    chat.handle(1, buy_cmd);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Compraste"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_energy(), energy_before - 3);
}

TEST_F(WorldTest, FailedMerchantCommandDoesNotSpendEnergy) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});
    const uint16_t energy_before = world.player(1)->get_energy();
    const uint32_t gold_before = world.player(1)->get_gold();

    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "@pierre",
                        .message = "/comprar papa 0"};
    chat.handle(1, buy_cmd);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Uso: /comprar"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_energy(), energy_before);
    EXPECT_EQ(world.player(1)->get_gold(), gold_before);
}

TEST_F(WorldTest, UnconsciousPlayerCannotUseMerchantCommands) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});
    world.player(1)->set_energy(0);
    ASSERT_TRUE(world.player(1)->is_unconscious());
    const uint32_t gold_before = world.player(1)->get_gold();

    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "@pierre",
                        .message = "/comprar papa 1"};
    chat.handle(1, buy_cmd);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].message, "No podes hacer eso ahora.");
    EXPECT_EQ(world.player(1)->get_energy(), 0u);
    EXPECT_EQ(world.player(1)->get_gold(), gold_before);
}

TEST_F(WorldTest, ChatNonMerchantCommandReturnsUnknownCommandError) {
    World world(load_default_map(), event_log);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));

    ChatMessage cmd{.type = ChatMessageType::NPC_COMMAND,
                    .sender_name = "alice",
                    .target_name = "",
                    .message = "/ayuda"};

    chat.handle(1, cmd);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(delegate.delivered[0].message.find("Comando no reconocido"), std::string::npos);
    EXPECT_EQ(delegate.delivered[0].message.find("No hay ningun comerciante cerca"),
              std::string::npos);
}

TEST_F(WorldTest, ChatNpcCommandWithoutTargetFailsWhenNoMerchantNearby) {
    GameConfig config;
    config.economy.prices[ItemType::POTATO_SEED] = ItemPrices{.buy = 10, .sell = 0};
    World world(load_default_map(), event_log, config);
    TestChatDelegate delegate;
    ChatManager chat(world, delegate);

    ASSERT_TRUE(world.add_player(1, "alice"));
    world.add_player_gold(1, 500);
    const uint32_t gold_before = world.player(1)->get_gold();

    // Jugador en la granja (ZONE_FARM), no hay comerciantes en esta zona
    ChatMessage buy_cmd{.type = ChatMessageType::NPC_COMMAND,
                        .sender_name = "alice",
                        .target_name = "",
                        .message = "/comprar papa 1"};

    chat.handle(1, buy_cmd);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered[0].type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(delegate.delivered[0].message.find("No hay ningun comerciante cerca."),
              std::string::npos)
            << "Actual: " << delegate.delivered[0].message;
    EXPECT_EQ(world.player(1)->get_gold(), gold_before);
}

TEST_F(WorldTest, FindMerchantAtUsesClickedTileNotClosest) {
    World world(load_default_map(), event_log);
    ASSERT_TRUE(world.add_player(1, "alice"));
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 8.5f});

    Merchant* nearest = world.find_merchant_in_reach(1, INTERACTION_REACH);
    ASSERT_NE(nearest, nullptr);
    EXPECT_EQ(nearest->get_name(), "Pierre");

    Merchant* clicked = world.find_merchant_at(1, 3.5f, 9.5f, INTERACTION_REACH);
    ASSERT_NE(clicked, nullptr);
    EXPECT_EQ(clicked->get_name(), "Marnie");
}

TEST_F(WorldTest, InteractionReachRejectsFarTile) {
    World world(load_default_map(), event_log);
    ASSERT_TRUE(world.add_player(1, "alice"));
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});

    EXPECT_TRUE(world.is_interaction_in_reach(1, 3.5f, 7.5f, INTERACTION_REACH));
    EXPECT_FALSE(world.is_interaction_in_reach(1, 10.5f, 10.5f, INTERACTION_REACH));
    EXPECT_EQ(world.find_merchant_at(1, 10.5f, 10.5f, INTERACTION_REACH), nullptr);
}


TEST_F(WorldTest, FindMerchantInReachProvidesGreeting) {
    World world(load_default_map(), event_log);
    ASSERT_TRUE(world.add_player(1, "alice"));

    // Jugador en el pueblo (ZONE_TOWN) al lado de Pierre (3.5, 7.5)
    world.player(1)->set_zone_id(default_map::ZONE_TOWN);
    world.player(1)->set_position(Position{3.5f, 7.0f});

    Merchant* merchant = world.find_merchant_in_reach(1, INTERACTION_REACH);
    ASSERT_NE(merchant, nullptr);
    EXPECT_EQ(merchant->get_name(), "Pierre");
    EXPECT_NE(merchant->greeting().find("Pierre"), std::string::npos);
    EXPECT_NE(merchant->greeting().find("/consultar_catalogo"), std::string::npos);
}

TEST_F(WorldTest, TownHasMarnie) {
    World world = make_world();

    Merchant* marnie = world.find_merchant("marnie");
    ASSERT_NE(marnie, nullptr);
    EXPECT_EQ(marnie->get_name(), "Marnie");
}

TEST_F(WorldTest, PlayerAddedWithCustomAppearanceReflectsInSnapshot) {
    World world(load_default_map(), event_log);
    PlayerAppearance appearance{
            .hat = 10,
            .hair = 3,
            .shirt = 4,
            .pants = 5,
    };
    ASSERT_TRUE(world.add_player(1, "custom_player", appearance));

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    expect_appearance_eq(player->get_appearance(), appearance);
    expect_appearance_eq(player->to_snapshot().appearance, appearance);
}

// --- Plantar ---

// Cuantas unidades hay en ese slot del inventario del jugador.
static uint8_t quantity_in_slot(const World& world, uint32_t id, uint8_t slot) {
    return world.player(id)->to_inventory().slots[slot].quantity;
}

// Sobre tierra arada la semilla se planta, se consume y cansa.
TEST_F(WorldTest, SeedPlantsOnTilledSoil) {
    World world = make_world();
    equip(world, 1, 2);
    use_tool(world, 1);
    ASSERT_EQ(tiles_of(world).size(), 1u);
    const uint8_t seeds_before = quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT);
    ASSERT_GT(seeds_before, 0u);

    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tiles = tiles_of(world);
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_EQ(tiles[0].crop_type, CropType::STRAWBERRY);
    EXPECT_EQ(tiles[0].growth_percent, 0u);
    // Se gasto una sola semilla.
    EXPECT_EQ(quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT), seeds_before - 1);
    // Arar y plantar cansan: 2 de energia cada uno sobre 100.
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 96u);
}

// La hora del reloj llega hasta el cultivo: plantado a la noche y regado en el
// acto no paga los riegos que la planta pedia antes de existir.
TEST_F(WorldTest, PlantingAtNightAndWateringAtOnceOwesNothing) {
    World world = make_world();
    for (int i = 0; i < 70; ++i) {
        world.update(10.0f);
    }
    // Ya paso el limite de los dos riegos de una frutilla plantada a las 6:00.
    ASSERT_GE(world.game_time_minutes(), 22 * 60);

    equip(world, 1, 2);  // pala
    use_tool(world, 1);
    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1);
    equip(world, 1, 1);  // regadera
    use_tool(world, 1);
    use_tool(world, 1);

    const std::vector<FarmTileSave> tiles = world.save_farm();
    ASSERT_EQ(tiles.size(), 1u);
    ASSERT_EQ(tiles[0].crop, CropType::STRAWBERRY);
    ASSERT_EQ(tiles[0].waterings_today, 2u);
    EXPECT_EQ(tiles[0].late_waterings, 0u);
}

// Suelo no tratado no puede ser cultivado (enunciado): no se planta, no se
// gasta la semilla y no cansa.
TEST_F(WorldTest, SeedDoesNothingOnUntilledGround) {
    World world = make_world();
    const uint8_t seeds_before = quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT);

    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT), seeds_before);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

// Una semilla no reemplaza lo que ya esta creciendo, ni se gasta en el intento.
TEST_F(WorldTest, SeedDoesNotReplaceAnExistingCrop) {
    World world = make_world();
    equip(world, 1, 2);
    use_tool(world, 1);
    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1);
    const uint8_t seeds_after_planting = quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT);

    // Segundo intento sobre la misma celda.
    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tiles = tiles_of(world);
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_EQ(tiles[0].crop_type, CropType::STRAWBERRY);
    EXPECT_EQ(quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT), seeds_after_planting);
}

// Fuera de la granja no se planta, aunque la celda de otra zona tenga el mismo
// (x, y) que una celda arada: la clave de la Farm no lleva zone_id.
TEST_F(WorldTest, SeedDoesNothingOutsideTheFarm) {
    World world = make_world();
    equip(world, 1, STRAWBERRY_SEED_SLOT);
    walk(world, 1, 0.0f, 1.0f, 4.0f);
    ASSERT_EQ(world.player(1)->zone_id(), default_map::ZONE_TOWN);
    const uint8_t seeds_before = quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT);

    use_tool(world, 1);

    EXPECT_TRUE(tiles_of(world).empty());
    EXPECT_EQ(quantity_in_slot(world, 1, STRAWBERRY_SEED_SLOT), seeds_before);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
}

// Cada semilla planta su propio cultivo: el switch no las confunde.
TEST_F(WorldTest, EachSeedPlantsItsOwnCrop) {
    World world = make_world();
    equip(world, 1, 2);
    use_tool(world, 1);

    // Slot 5 es la segunda de all_crops(): la cebolla de verdeo.
    equip(world, 1, 5);
    use_tool(world, 1);

    const std::vector<TileCropSnapshot> tiles = tiles_of(world);
    ASSERT_EQ(tiles.size(), 1u);
    EXPECT_EQ(tiles[0].crop_type, CropType::GREEN_ONION);
}

// --- INTERACT sobre cultivos y los guards ---

// El test de punta a punta de la cosecha: el INTERACT levanta la fruta, la
// calidad viaja estampada en el slot y la celda queda rebrotando.
TEST_F(WorldTest, InteractHarvestsAReadyCropWithItsQuality) {
    World world = make_world();
    const TilePos tile{8, 9};
    grow_a_ready_strawberry(world, 1, tile);
    const uint8_t energy_before = world.player(1)->to_snapshot().energy_percent;

    world.apply_action(1, interact_action(tile));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::STRAWBERRY), 1u);
    EXPECT_LT(world.player(1)->to_snapshot().energy_percent, energy_before);
    // La frutilla rebrota: la celda sigue sembrada pero ya no esta lista.
    EXPECT_FALSE(world.get_farm().is_ready_to_harvest(tile));
    EXPECT_EQ(world.get_farm().crop_at(tile), CropType::STRAWBERRY);
}

TEST_F(WorldTest, HarvestingARipeCropRecordsCropHarvestedEvent) {
    World world = make_world();
    const TilePos tile{8, 9};
    grow_a_ready_strawberry(world, 1, tile);
    event_log.take();

    world.apply_action(1, interact_action(tile));
    const std::vector<GameEvent> recorded = event_log.take();

    ASSERT_EQ(recorded.size(), 1u);
    const GameEvent& event = recorded[0];
    EXPECT_EQ(event.type, GameEventType::CROP_HARVESTED);
    EXPECT_EQ(event.actor_id, 1u);
    EXPECT_EQ(event.zone_id, default_map::ZONE_FARM);
    EXPECT_EQ(event.tile_x, tile.x);
    EXPECT_EQ(event.tile_y, tile.y);
}

TEST_F(WorldTest, InteractingWithAnUnripeCropRecordsNoEvent) {
    World world = make_world();
    const TilePos tile{8, 9};
    equip(world, 1, HOE_SLOT);
    use_tool(world, 1, tile);
    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1, tile);
    event_log.take();

    world.apply_action(1, interact_action(tile));
    const std::vector<GameEvent> recorded = event_log.take();

    EXPECT_TRUE(recorded.empty());
}

// La calidad que llega al inventario es la que la celda tenia para dar, no un
// cero por descuido: el slot la lleva en su campo quality.
TEST_F(WorldTest, TheHarvestedCropCarriesAQualityInItsSlot) {
    World world = make_world();
    const TilePos tile{8, 9};
    grow_a_ready_strawberry(world, 1, tile);

    world.apply_action(1, interact_action(tile));

    bool found = false;
    for (const InventorySlot& slot: world.player(1)->to_inventory().slots) {
        if (slot.type == ItemType::STRAWBERRY) {
            found = true;
            // Cuidado impecable: no puede salir en la calidad mas baja.
            EXPECT_GT(slot.quality, static_cast<uint8_t>(Quality::BASE));
        }
    }
    EXPECT_TRUE(found);
}

// Verde no se cosecha, y el intento no cuesta energia.
TEST_F(WorldTest, InteractDoesNotHarvestAnUnripeCrop) {
    World world = make_world();
    const TilePos tile{8, 9};
    equip(world, 1, HOE_SLOT);
    use_tool(world, 1, tile);
    equip(world, 1, STRAWBERRY_SEED_SLOT);
    use_tool(world, 1, tile);
    ASSERT_FALSE(world.get_farm().is_ready_to_harvest(tile));
    const uint8_t energy_before = world.player(1)->to_snapshot().energy_percent;

    world.apply_action(1, interact_action(tile));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::STRAWBERRY), 0u);
    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, energy_before);
    EXPECT_EQ(world.get_farm().crop_at(tile), CropType::STRAWBERRY);
}

// Una celda sin nada resuelve a NoTarget: no pasa nada y no cuesta energia.
TEST_F(WorldTest, InteractOnAnEmptyCellDoesNothing) {
    World world = make_world();

    world.apply_action(1, interact_action(TilePos{8, 9}));

    EXPECT_EQ(world.player(1)->to_snapshot().energy_percent, 100u);
    EXPECT_TRUE(tiles_of(world).empty());
}

// Un jugador inconsciente no actua: su dia termino. Antes este guard vivia
// escondido adentro de AnimalSystem::collect.
TEST_F(WorldTest, InteractWhileUnconsciousCollectsNothing) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    world.player(1)->set_energy(0);
    ASSERT_TRUE(world.player(1)->is_unconscious());

    world.apply_action(1, interact_action(FIRST_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 0u);
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}

// La variante que importa del guard anterior: FarmingSystem::harvest NO chequea
// is_unconscious (igual que till, water y plant, porque para USE_TOOL el guard
// vive arriba), asi que el del World es lo unico que frena esto.
TEST_F(WorldTest, InteractWhileUnconsciousDoesNotHarvest) {
    World world = make_world();
    const TilePos tile{8, 9};
    grow_a_ready_strawberry(world, 1, tile);
    world.player(1)->set_energy(0);
    ASSERT_TRUE(world.player(1)->is_unconscious());

    world.apply_action(1, interact_action(tile));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::STRAWBERRY), 0u);
    EXPECT_TRUE(world.get_farm().is_ready_to_harvest(tile));
}

// Con una accion en curso el INTERACT se descarta, igual que el USE_TOOL: si no,
// se puede ordeñar en medio del golpe de la herramienta.
TEST_F(WorldTest, InteractDuringAnotherActionIsIgnored) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    world.player(1)->set_position(Position(2.5f, 2.5f));
    equip(world, 1, HOE_SLOT);
    start_use_tool(world, 1, TilePos{2, 3});
    ASSERT_TRUE(world.player(1)->is_action_in_progress());

    world.apply_action(1, interact_action(FIRST_COW_TILE));

    EXPECT_EQ(count_inventory_item(*world.player(1), ItemType::MILK), 0u);
    EXPECT_TRUE(world.get_farm().get_animals()[0].is_ready());
}

TEST_F(WorldTest, UnconsciousPlayerCannotMove) {
    World world = make_world();
    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    const Position initial_pos = player->position();
    player->set_energy(0);
    ASSERT_TRUE(player->is_unconscious());

    world.apply_move_input(1, MoveInput{0, 1});
    world.update(0.5f);

    EXPECT_FLOAT_EQ(player->position().x, initial_pos.x);
    EXPECT_FLOAT_EQ(player->position().y, initial_pos.y);
}

TEST_F(WorldTest, UnconsciousPlayerDiscardsPreviousMoveInput) {
    World world = make_world();
    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    const Position initial_pos = player->position();

    world.apply_move_input(1, MoveInput{0, 1});
    player->set_energy(0);
    ASSERT_TRUE(player->is_unconscious());
    world.update(0.5f);

    player->set_energy(50);
    ASSERT_FALSE(player->is_unconscious());
    world.update(0.5f);

    EXPECT_FLOAT_EQ(player->position().x, initial_pos.x);
    EXPECT_FLOAT_EQ(player->position().y, initial_pos.y);
}

TEST_F(WorldTest, EmptyWorldDoesNotEndDayEarly) {
    World world(load_default_map(), event_log);

    EXPECT_FALSE(world.update(0.5f).day_ended);
}

TEST_F(WorldTest, OneUnconsciousPlayerDoesNotEndDayEarly) {
    World world = make_world();
    ASSERT_TRUE(world.add_player(2, "beto"));
    world.player(1)->set_energy(0);
    ASSERT_TRUE(world.player(1)->is_unconscious());

    Player* teammate = world.player(2);
    ASSERT_NE(teammate, nullptr);
    teammate->set_position(Position(10.5f, 10.5f));
    const float initial_y = teammate->position().y;
    world.apply_move_input(2, MoveInput{0, 1});

    const WorldUpdateResult result = world.update(0.5f);

    EXPECT_FALSE(result.day_ended);
    EXPECT_GT(teammate->position().y, initial_y);
}

TEST_F(WorldTest, AllUnconsciousPlayersEndDayEarly) {
    World world = make_world();
    ASSERT_TRUE(world.add_player(2, "beto"));
    world.player(1)->set_energy(0);
    world.player(2)->set_energy(0);

    EXPECT_TRUE(world.update(0.5f).day_ended);
    EXPECT_EQ(world.current_day(), 1u);

    world.advance_day();

    EXPECT_EQ(world.current_day(), 2u);
    for (uint32_t id: {1u, 2u}) {
        const Player* player = world.player(id);
        ASSERT_NE(player, nullptr);
        EXPECT_FALSE(player->is_unconscious());
        EXPECT_EQ(player->zone_id(), default_map::ZONE_HOUSE);
        EXPECT_EQ(player->to_snapshot().health_percent, 50u);
        EXPECT_EQ(player->to_snapshot().energy_percent, 50u);
    }
}

TEST_F(WorldTest, PlayerMovementIsBlockedByAnimalObstacle) {
    World world = make_world();
    world.restore_animals({AnimalSave{AnimalType::COW, 0, 2.0f, 2.0f, default_map::ZONE_BARN}});
    world.player(1)->set_zone_id(default_map::ZONE_BARN);
    const Position initial_pos(2.5f, 1.5f);
    world.player(1)->set_position(initial_pos);

    world.apply_move_input(1, MoveInput{0, 1});
    world.update(0.5f);

    const Position new_pos = world.player(1)->position();
    EXPECT_LT(new_pos.y, 2.5f);
}

TEST_F(WorldTest, LoadingUnconsciousPlayerStaysUnconsciousUntilDayEnds) {
    World world(load_default_map(), event_log);

    PlayerSave save;
    save.name = "pelusito";
    save.username = "bruno";
    save.zone_id = default_map::ZONE_DUNGEON_LEVEL_1;
    // Usamos la posicion de llegada del portal (tile reservado: nunca puede
    // tener una roca mineral spawnada), para que el test no sea flaky.
    save.pos_x = 1.5f;
    save.pos_y = 2.5f;
    save.health_current = 0;
    save.health_max = 100;
    save.energy_current = 0;
    save.energy_max = 100;
    save.bed_slot = 0;
    save.inventory.push_back(InventorySlot{ItemType::PICKAXE, 1});

    ASSERT_TRUE(world.add_player_from_save(1, save));

    const Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    EXPECT_TRUE(player->is_unconscious());
    EXPECT_EQ(player->zone_id(), default_map::ZONE_DUNGEON_LEVEL_1);
    EXPECT_FLOAT_EQ(player->position().x, 1.5f);
    EXPECT_FLOAT_EQ(player->position().y, 2.5f);
    EXPECT_EQ(player->to_snapshot().health_percent, 0u);
    EXPECT_EQ(player->to_snapshot().energy_percent, 0u);
    EXPECT_EQ(count_inventory_item(*player, ItemType::PICKAXE), 1u);

    ASSERT_TRUE(world.update(0.5f).day_ended);
    world.advance_day();

    player = world.player(1);
    ASSERT_NE(player, nullptr);
    EXPECT_FALSE(player->is_unconscious());
    EXPECT_EQ(player->zone_id(), default_map::ZONE_HOUSE);
    EXPECT_EQ(player->to_snapshot().health_percent, 50u);
    EXPECT_EQ(player->to_snapshot().energy_percent, 50u);
    EXPECT_EQ(count_inventory_item(*player, ItemType::PICKAXE), 1u);
}

TEST_F(WorldTest, LoadingUnconsciousPlayerWithConsciousTeammateDoesNotEndDayEarly) {
    World world(load_default_map(), event_log);

    PlayerSave save;
    save.name = "pelusito";
    save.username = "bruno";
    save.zone_id = default_map::ZONE_DUNGEON_LEVEL_1;
    save.pos_x = 1.5f;
    save.pos_y = 2.5f;
    save.health_current = 0;
    save.health_max = 100;
    save.energy_current = 0;
    save.energy_max = 100;
    save.bed_slot = 0;

    ASSERT_TRUE(world.add_player_from_save(1, save));
    ASSERT_TRUE(world.add_player(2, "beto"));
    EXPECT_FALSE(world.update(0.5f).day_ended);

    world.player(2)->set_energy(0);
    EXPECT_TRUE(world.update(0.5f).day_ended);
}

TEST_F(WorldTest, PickaxeDestroysSpawnedDungeonMineral) {
    World world = make_world();
    Zone* zone = world.get_map().find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(zone, nullptr);

    Room* room = world.get_dungeon().find_room(zone->id());
    ASSERT_NE(room, nullptr);
    ASSERT_FALSE(room->get_rocks().empty());

    TilePos rock_tile(0, 0);
    std::optional<TilePos> player_tile;
    const int offset_x[4] = {0, 0, -1, 1};
    const int offset_y[4] = {-1, 1, 0, 0};

    for (const MineralRock& rock: room->get_rocks()) {
        if (rock.is_destroyed()) {
            continue;
        }

        const TilePos candidate_rock = rock.get_position();
        for (int index = 0; index < 4; ++index) {
            const int x = static_cast<int>(candidate_rock.x) + offset_x[index];
            const int y = static_cast<int>(candidate_rock.y) + offset_y[index];
            if (x < 0 || y < 0 || x >= static_cast<int>(zone->width()) ||
                y >= static_cast<int>(zone->height())) {
                continue;
            }

            const TilePos candidate_player(static_cast<uint16_t>(x), static_cast<uint16_t>(y));
            if (zone->is_solid_at(candidate_player.x, candidate_player.y) ||
                zone->is_occupied_at(candidate_player.x, candidate_player.y) ||
                zone->find_entity_at(EntityKind::PORTAL, candidate_player.x, candidate_player.y) !=
                        nullptr) {
                continue;
            }

            rock_tile = candidate_rock;
            player_tile = candidate_player;
            break;
        }

        if (player_tile.has_value()) {
            break;
        }
    }

    ASSERT_TRUE(player_tile.has_value());

    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->set_zone_id(zone->id());
    player->set_position(Position(static_cast<float>(player_tile->x) + 0.5f,
                                  static_cast<float>(player_tile->y) + 0.5f));

    for (int hit = 0; hit < 5; ++hit) {
        use_tool(world, 1, rock_tile);
    }

    bool destroyed = false;
    for (const MineralRock& rock: room->get_rocks()) {
        // cppcheck-suppress useStlAlgorithm
        if (rock.get_position() == rock_tile) {
            destroyed = rock.is_destroyed();
            break;
        }
    }

    EXPECT_TRUE(destroyed);
    EXPECT_FALSE(zone->is_solid_at(rock_tile.x, rock_tile.y));
}

TEST_F(WorldTest, UnconsciousPlayerCannotMine) {
    World world = make_world();
    Zone* zone = world.get_map().find_zone(default_map::ZONE_DUNGEON_LEVEL_1);
    ASSERT_NE(zone, nullptr);

    Room* room = world.get_dungeon().find_room(zone->id());
    ASSERT_NE(room, nullptr);
    ASSERT_FALSE(room->get_rocks().empty());

    const TilePos rock_tile = room->get_rocks()[0].get_position();
    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->set_zone_id(zone->id());
    player->set_position(Position(static_cast<float>(rock_tile.x) + 0.5f,
                                  static_cast<float>(rock_tile.y) + 0.5f));
    player->set_health(0);
    ASSERT_TRUE(player->is_unconscious());

    use_tool(world, 1, rock_tile);

    EXPECT_FALSE(room->get_rocks()[0].is_destroyed());
    EXPECT_TRUE(zone->is_solid_at(rock_tile.x, rock_tile.y));
}

TEST_F(WorldTest, ChestContentsForIncludesZoneId) {
    World world = make_world();
    const TilePos chest_tile(2, 2);
    ASSERT_TRUE(world.get_farm().place_chest(chest_tile, default_map::ZONE_HOUSE));

    Chest* chest = world.get_farm().chest_at(default_map::ZONE_HOUSE, chest_tile);
    ASSERT_NE(chest, nullptr);
    chest->get_items().add_item(ItemType::STRAWBERRY, 5, 2);

    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->set_zone_id(default_map::ZONE_HOUSE);
    player->set_position(Position(2.5f, 2.5f));

    const std::optional<ChestContents> contents = world.chest_contents_for(1, 2.5f, 2.5f);

    ASSERT_TRUE(contents.has_value());
    EXPECT_EQ(contents->zone_id, default_map::ZONE_HOUSE);
    EXPECT_EQ(contents->tile_x, chest_tile.x);
    EXPECT_EQ(contents->tile_y, chest_tile.y);
    ASSERT_FALSE(contents->slots.empty());
    EXPECT_EQ(contents->slots[0].type, ItemType::STRAWBERRY);
    EXPECT_EQ(contents->slots[0].quantity, 5u);
    EXPECT_EQ(contents->slots[0].quality, 2);
}

TEST_F(WorldTest, ChestContentsForRejectsNonHouseZone) {
    World world = make_world();
    const TilePos chest_tile(2, 2);
    ASSERT_TRUE(world.get_farm().place_chest(chest_tile, default_map::ZONE_FARM));

    Player* player = world.player(1);
    ASSERT_NE(player, nullptr);
    player->set_zone_id(default_map::ZONE_FARM);
    player->set_position(Position(2.5f, 2.5f));

    EXPECT_FALSE(world.chest_contents_for(1, 2.5f, 2.5f).has_value());
}
