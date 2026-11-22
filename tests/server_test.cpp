#include "server.h"

#include <thread>

#include <gtest/gtest.h>

#include "client_protocol.h"

namespace {
const char* const TEST_USER = "user_a";
const char* const OTHER_USER = "user_b";
}  // namespace

// El cliente crea una partida con CREATE_GAME (mapa por defecto) y recibe
// JOIN_RESPONSE con el codigo elegido; recien ahi manda MOVE_INPUT y el
// servidor responde WORLD_SNAPSHOT con su jugador adentro.
TEST(ServerIntegrationTest, CreateGameThenMoveReturnsWorldSnapshot) {
    const char* port = "47999";

    ServerApp server(port, TEST_MAPS_DIR);
    std::thread server_thread([&server]() {
        server.start();
        server.join();
    });

    ClientProtocol client(Socket("127.0.0.1", port));

    client.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "bruno",
            .game_name = "partida de prueba",
            .map_name = "",
            .multiplayer = false,
    });
    ASSERT_EQ(client.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    const JoinResponse response = client.receive_join_response();
    ASSERT_EQ(response.status, JoinStatus::SUCCESS);
    // El JoinResponse trae el codigo de invitacion generado, no el nombre.
    EXPECT_EQ(response.game_code.size(), 6u);
    EXPECT_NE(response.game_code, "partida de prueba");
    // Y trae el ID de red del mapa (stem del archivo) para que el cliente
    // sepa que asset cargar.
    EXPECT_EQ(response.map_name, DEFAULT_MAP_NAME);

    // Al entrar, el servidor le manda su inventario con las herramientas
    // iniciales. Hay que consumirlo para no desincronizar el stream.
    ASSERT_EQ(client.receive_event_type(), ServerEventType::INVENTORY_UPDATE);
    const Inventory inventory = client.receive_inventory();
    EXPECT_EQ(inventory.player_id, response.assigned_player_id);
    EXPECT_EQ(inventory.equipped_slot, 0u);
    EXPECT_EQ(inventory.slots.size(), 9u);
    EXPECT_EQ(inventory.slots[0].type, ItemType::PICKAXE);

    ASSERT_EQ(client.receive_event_type(), ServerEventType::COMMUNITY_CENTER_STATUS);
    client.receive_community_center_status();

    MoveInput move{.dir_x = 1.0f, .dir_y = 0.0f};
    client.send_move_input(move);

    ASSERT_EQ(client.receive_event_type(), ServerEventType::WORLD_SNAPSHOT);
    WorldSnapshot snapshot = client.receive_world_snapshot();
    EXPECT_GE(snapshot.current_tick, 1u);
    ASSERT_EQ(snapshot.players.size(), 1u);
    EXPECT_EQ(snapshot.players[0].player_id, response.assigned_player_id);
    EXPECT_EQ(snapshot.players[0].zone_id, 0u);  // spawnea en la granja

    server.stop();
    server_thread.join();
}

// CREATE_GAME con un mapa que no existe en el registry se rechaza sin crear
// nada: el jugador no entra, sigue en el lobby y puede reintentar con un
// mapa valido (y un nombre de partida que no este tomado).
TEST(ServerIntegrationTest, CreateGameWithUnknownMapIsRejected) {
    const char* port = "48098";

    ServerApp server(port, TEST_MAPS_DIR);
    std::thread server_thread([&server]() {
        server.start();
        server.join();
    });

    ClientProtocol client(Socket("127.0.0.1", port));

    client.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "bruno",
            .game_name = "fallida",
            .map_name = "mapa-que-no-existe",
            .multiplayer = false,
    });
    ASSERT_EQ(client.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client.receive_join_response().status, JoinStatus::GAME_NOT_FOUND);

    // Con el mapa por defecto explicito si entra, en una partida nueva.
    client.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "bruno",
            .game_name = "partida-2",
            .map_name = DEFAULT_MAP_NAME,
            .multiplayer = false,
    });
    ASSERT_EQ(client.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client.receive_join_response().status, JoinStatus::SUCCESS);

    server.stop();
    server_thread.join();
}

// CREATE_GAME con un nombre de jugador invalido (vacio) se rechaza sin crear
// la partida: el jugador sigue en el lobby y puede reintentar con el MISMO
// game_name y un nombre valido (si no, quedaria una partida fantasma con el
// codigo ocupado).
TEST(ServerIntegrationTest, CreateGameWithInvalidPlayerNameIsRejected) {
    const char* port = "47997";

    ServerApp server(port, TEST_MAPS_DIR);
    std::thread server_thread([&server]() {
        server.start();
        server.join();
    });

    ClientProtocol client(Socket("127.0.0.1", port));

    client.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "",
            .game_name = "partida",
            .map_name = "",
            .multiplayer = false,
    });
    ASSERT_EQ(client.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client.receive_join_response().status, JoinStatus::INVALID_NAME);

    // Mismo game_name, ahora con nombre valido: entra, lo que prueba que la
    // partida rechazada no se creo (el codigo no quedo tomado).
    client.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "bruno",
            .game_name = "partida",
            .map_name = "",
            .multiplayer = false,
    });
    ASSERT_EQ(client.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client.receive_join_response().status, JoinStatus::SUCCESS);

    server.stop();
    server_thread.join();
}

// Un jugador nuevo no puede unirse usando el nombre: necesita el codigo de
// invitacion generado por el servidor.
TEST(ServerIntegrationTest, JoinGameRequiresInviteCode) {
    const char* port = "47996";

    ServerApp server(port, TEST_MAPS_DIR);
    std::thread server_thread([&server]() {
        server.start();
        server.join();
    });

    ClientProtocol creator(Socket("127.0.0.1", port));
    creator.send_create_game(CreateGame{
            .username = TEST_USER,
            .player_name = "ana",
            .game_name = "partida-estricta",
            .map_name = "",
            .multiplayer = true,
    });
    ASSERT_EQ(creator.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    const JoinResponse created = creator.receive_join_response();
    ASSERT_EQ(created.status, JoinStatus::SUCCESS);
    ASSERT_EQ(creator.receive_event_type(), ServerEventType::INVENTORY_UPDATE);
    creator.receive_inventory();
    ASSERT_EQ(creator.receive_event_type(), ServerEventType::COMMUNITY_CENTER_STATUS);
    creator.receive_community_center_status();

    ClientProtocol joiner(Socket("127.0.0.1", port));
    joiner.send_join_game(JoinGame{
            .username = OTHER_USER,
            .player_name = "beto",
            .game_code = "partida-estricta",
    });
    ASSERT_EQ(joiner.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(joiner.receive_join_response().status, JoinStatus::GAME_NOT_FOUND);

    joiner.send_join_game(JoinGame{
            .username = OTHER_USER,
            .player_name = "beto",
            .game_code = created.game_code,
    });
    ASSERT_EQ(joiner.receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(joiner.receive_join_response().status, JoinStatus::SUCCESS);
    ASSERT_EQ(joiner.receive_event_type(), ServerEventType::INVENTORY_UPDATE);
    joiner.receive_inventory();
    ASSERT_EQ(joiner.receive_event_type(), ServerEventType::COMMUNITY_CENTER_STATUS);
    joiner.receive_community_center_status();

    server.stop();
    server_thread.join();
}
