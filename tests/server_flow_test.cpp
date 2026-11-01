#include <atomic>
#include <chrono>
#include <exception>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "../server/src/client_handler/client_handler.h"
#include "../server/src/client_handler/incoming_command.h"

#include "client_protocol.h"
#include "server.h"

// Tests de FLUJO cliente<->servidor: un cliente que se conecta y manda algo,
// lo que pasa con stop() mientras hay clientes conectados, desconexiones
// abruptas, trafico concurrente de varios clientes y el lobby multiparto
// (CREATE crea partidas nuevas; JOIN entra a las existentes).
class ServerFlowTest: public ::testing::Test {
protected:
    // Corre stop()+join() con un limite de tiempo para detectar cuelgues.
    // Si expira, se desliga el worker para no colgar el runner y se devuelve false.
    bool stop_and_join_within(ServerApp& server, std::chrono::milliseconds timeout) {
        auto promise = std::make_shared<std::promise<void>>();
        std::future<void> done = promise->get_future();

        std::thread worker([&server, promise]() {
            server.stop();
            server.join();
            try {
                promise->set_value();
            } catch (const std::future_error&) {
                // El test ya expiro y nadie espera el resultado.
            }
        });

        if (done.wait_for(timeout) == std::future_status::ready) {
            worker.join();
            return true;
        }
        worker.detach();
        return false;
    }

    std::unique_ptr<ClientProtocol> connect_client(const char* port) {
        return std::make_unique<ClientProtocol>(Socket("127.0.0.1", port));
    }

    // Arma un par de sockets TCP conectados entre si (para testear Match sin
    // pasar por ServerApp/Acceptor). El ctor Socket(int) es privado, por eso
    // usamos listener + connect.
    std::pair<Socket, Socket> make_socket_pair(const char* port) {
        Socket listener(port);

        std::optional<Socket> client;
        std::thread connector([&client, port]() { client.emplace("127.0.0.1", port); });
        Socket server_side = listener.accept();
        connector.join();

        return std::make_pair(std::move(server_side), std::move(*client));
    }

    // Al entrar a una partida el servidor manda el inventario inicial. Es
    // parte del handshake: hay que consumirlo o el stream queda corrido.
    bool read_inventory(ClientProtocol& client) {
        if (client.receive_event_type() != ServerEventType::INVENTORY_UPDATE) {
            return false;
        }
        client.receive_inventory();
        return true;
    }

    // Lee un WORLD_SNAPSHOT completo (opcode + payload). Consumir todo el payload
    // es imprescindible para no desincronizar el stream del cliente.
    bool read_world_snapshot(ClientProtocol& client) {
        if (client.receive_event_type() != ServerEventType::WORLD_SNAPSHOT) {
            return false;
        }
        client.receive_world_snapshot();
        return true;
    }

    // Manda un MOVE_INPUT y espera un WORLD_SNAPSHOT. Devuelve false si el
    // servidor corto la conexion o si algo fallo en el camino.
    bool move_and_read_snapshot(ClientProtocol& client) {
        client.send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});
        return read_world_snapshot(client);
    }

    // Crea una partida con CREATE_GAME y une al cliente a ella (handshake).
    // Verifica que la respuesta traiga SUCCESS y el codigo pedido. Recien
    // despues de esto el servidor le manda snapshots.
    bool create_client(ClientProtocol& client, const std::string& player_name,
                       const std::string& game_code,
                       const std::string& map_name = DEFAULT_MAP_NAME) {
        client.send_create_game(CreateGame{
                .player_name = player_name,
                .game_name = game_code,
                .map_name = map_name,
        });
        if (client.receive_event_type() != ServerEventType::JOIN_RESPONSE) {
            return false;
        }
        const JoinResponse response = client.receive_join_response();
        if (response.status != JoinStatus::SUCCESS || response.game_code != game_code) {
            return false;
        }
        return read_inventory(client);
    }

    // Une a un cliente a una partida YA existente (handshake con JOIN_GAME).
    bool join_client(ClientProtocol& client, const std::string& player_name,
                     const std::string& game_code) {
        client.send_join_game(JoinGame{
                .player_name = player_name,
                .game_code = game_code,
        });
        if (client.receive_event_type() != ServerEventType::JOIN_RESPONSE) {
            return false;
        }
        if (client.receive_join_response().status != JoinStatus::SUCCESS) {
            return false;
        }
        return read_inventory(client);
    }
};

// ============================================================
// ARRANQUE / PARADA
// ============================================================

// Apagar un servidor sin ningun cliente conectado no debe colgarse.
TEST_F(ServerFlowTest, StopWithoutAnyClient) {
    ServerApp server("48001", TEST_MAPS_DIR);
    server.start();

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Apagar el servidor con un cliente conectado (ya dentro de su partida) pero
// sin trafico: el Receiver esta bloqueado en recvall y el Sender en pop.
// stop() debe desbloquear a ambos y join() debe retornar.
TEST_F(ServerFlowTest, StopWithIdleConnectedClient) {
    const char* port = "48002";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    // Confirmamos que el handshake y el trafico funcionan con el server idle.
    ASSERT_TRUE(create_client(*client, "idle", "partida-idle"));
    ASSERT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Apagar el servidor mientras un cliente manda a full: carrera entre el
// push del Receiver a la lobby_queue y el close() de la misma. No debe
// colgarse ni romper.
TEST_F(ServerFlowTest, StopWhileClientIsSending) {
    const char* port = "48003";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    ASSERT_TRUE(create_client(*client, "sender", "partida-sender"));

    std::atomic<bool> keep_sending{true};
    std::thread sender([&]() {
        while (keep_sending.load()) {
            try {
                client->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});
            } catch (const std::exception&) {
                break;  // conexion cortada: el server ya se apago.
            }
        }
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));

    keep_sending.store(false);
    sender.join();
}

// ============================================================
// BROADCAST A VARIOS CLIENTES
// ============================================================

// El snapshot de un comando se emite a TODOS los clientes unidos a la
// partida: un cliente conectado (y ya unido) recibe el estado aunque no haya
// sido el que mando el comando.
TEST_F(ServerFlowTest, BroadcastReachesAllClients) {
    const char* port = "48004";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    // A crea la partida; B se une a la misma. Ambos completan el handshake:
    // recien ahi reciben snapshots.
    ASSERT_TRUE(create_client(*client_a, "cliente_a", "casa"));
    ASSERT_TRUE(join_client(*client_b, "cliente_b", "casa"));

    // Ahora Cliente A manda: el broadcast tiene que llegarle tambien a B.
    client_a->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});

    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// ============================================================
// DESCONEXIONES
// ============================================================

// Un cliente que se desconecta abruptamente (sin mandar nada) no debe
// tumbar al servidor: otro cliente puede conectarse y operar normalmente.
TEST_F(ServerFlowTest, AbruptDisconnectServerKeepsServing) {
    const char* port = "48005";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    {
        // Se conecta y se va sin mandar nada (queda en el lobby).
        auto client_a = connect_client(port);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    auto client_b = connect_client(port);
    EXPECT_TRUE(create_client(*client_b, "sobreviviente", "partida-nueva"));
    EXPECT_TRUE(move_and_read_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Apagar despues de que el cliente ya se desconecto: el Sender quedo
// bloqueado en pop y debe liberarse al cerrar la output_queue en stop().
TEST_F(ServerFlowTest, StopAfterClientDisconnected) {
    const char* port = "48006";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    ASSERT_TRUE(create_client(*client, "alejandra", "partida-solitaria"));
    EXPECT_TRUE(move_and_read_snapshot(*client));
    client.reset();  // cierra la conexion
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// ============================================================
// TRAFICO CONCURRENTE
// ============================================================

// Varios clientes de la MISMA partida mandando movimientos en simultaneo;
// despues un stop() limpio. Cada cliente debe haber recibido al menos un
// snapshot.
TEST_F(ServerFlowTest, ManyClientsThenStop) {
    const char* port = "48007";
    constexpr int kClients = 4;

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    std::vector<std::unique_ptr<ClientProtocol>> clients;
    clients.reserve(kClients);
    for (int i = 0; i < kClients; ++i) {
        clients.push_back(connect_client(port));
    }

    // El primero crea la partida, el resto se une; un nombre por cliente:
    // los repetidos no pasan el handshake.
    ASSERT_TRUE(create_client(*clients[0], "jugador0", "fiesta"));
    for (int i = 1; i < kClients; ++i) {
        ASSERT_TRUE(join_client(*clients[i], "jugador" + std::to_string(i), "fiesta"));
    }

    std::atomic<bool> keep_sending{true};
    std::vector<int> snapshots_received(kClients, 0);
    std::vector<std::thread> workers;
    workers.reserve(kClients);

    for (int i = 0; i < kClients; ++i) {
        workers.emplace_back([&, i]() {
            while (keep_sending.load()) {
                try {
                    clients[i]->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});
                    if (read_world_snapshot(*clients[i])) {
                        ++snapshots_received[i];
                    }
                } catch (const std::exception&) {
                    break;  // conexion cortada: el server ya se apago.
                }
            }
        });
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));

    keep_sending.store(false);
    for (auto& worker: workers) {
        worker.join();
    }

    for (int i = 0; i < kClients; ++i) {
        EXPECT_GE(snapshots_received[i], 1) << "cliente " << i << " no recibio snapshots";
    }
}

// ============================================================
// REAPING DE CLIENTES DESCONECTADOS
// ============================================================

// Un cliente que se desconecta tiene que salir del match solo, sin depender
// de que haya trafico: el game loop corre Match::on_tick() en cada tick.
TEST_F(ServerFlowTest, DisconnectedClientIsReaped) {
    const char* port = "48008";

    MapRegistry maps(TEST_MAPS_DIR);
    const Map* initial_map = maps.find(DEFAULT_MAP_NAME);
    ASSERT_NE(initial_map, nullptr);
    Match match(*initial_map, "codigo", DEFAULT_MAP_NAME);
    match.start();

    Queue<IncomingCommand> test_queue;
    auto [server_side, client_side] = make_socket_pair(port);
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, test_queue);
    handler->start();  // en produccion lo hace el lobby (accept_client)
    ASSERT_EQ(match.try_join_client(handler, "bruno"), JoinStatus::SUCCESS);
    ASSERT_EQ(match.client_count(), 1u);

    client_side.close();  // el cliente se va

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (match.client_count() != 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(match.client_count(), 0u);

    match.stop();
    match.join();
}

// Un comando desconocido corta la conexion y el cliente se reapea.
TEST_F(ServerFlowTest, UnknownCommandDisconnectsClient) {
    const char* port = "48009";

    MapRegistry maps(TEST_MAPS_DIR);
    const Map* initial_map = maps.find(DEFAULT_MAP_NAME);
    ASSERT_NE(initial_map, nullptr);
    Match match(*initial_map, "codigo", DEFAULT_MAP_NAME);
    match.start();

    Queue<IncomingCommand> test_queue;
    auto [server_side, client_side] = make_socket_pair(port);
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, test_queue);
    handler->start();  // en produccion lo hace el lobby (accept_client)
    ASSERT_EQ(match.try_join_client(handler, "bruno"), JoinStatus::SUCCESS);
    ASSERT_EQ(match.client_count(), 1u);

    const uint8_t unknown_opcode = 0xFF;
    client_side.sendall(&unknown_opcode, sizeof(unknown_opcode));

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (match.client_count() != 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(match.client_count(), 0u);

    match.stop();
    match.join();
}

// ============================================================
// LOBBY MULTIPARTA (CREATE / JOIN)
// ============================================================

// Un codigo de partida inexistente no entra y no rompe nada: responde
// GAME_NOT_FOUND, el cliente sigue en el lobby y puede reintentar creando
// su propia partida.
TEST_F(ServerFlowTest, JoinWithUnknownCodeIsRejected) {
    const char* port = "48010";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);

    client->send_join_game(JoinGame{.player_name = "bruno", .game_code = "otro-codigo"});
    ASSERT_EQ(client->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client->receive_join_response().status, JoinStatus::GAME_NOT_FOUND);

    // Reintenta creando una partida propia y sigue funcionando.
    EXPECT_TRUE(create_client(*client, "bruno", "granja"));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un nombre vacio o repetido no deja entrar; el cliente que ya esta adentro
// sigue recibiendo snapshots normalmente.
TEST_F(ServerFlowTest, JoinWithInvalidNameIsRejected) {
    const char* port = "48011";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    ASSERT_TRUE(create_client(*client_a, "ana", "granja"));

    // Nombre vacio.
    client_b->send_join_game(JoinGame{.player_name = "", .game_code = "granja"});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::INVALID_NAME);

    // Mismo nombre que client_a (todavia no se desconecto).
    client_b->send_join_game(JoinGame{.player_name = "ana", .game_code = "granja"});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::INVALID_NAME);

    // El rechazo no lo saca del lobby: puede reintentar con un nombre valido
    // (sin soft-lock).
    EXPECT_TRUE(join_client(*client_b, "beto", "granja"));

    // El rechazo no afecta al que ya estaba: sigue jugando.
    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un cliente que se desconecta en medio del handshake (sin leer la
// respuesta) no debe tumbar al servidor: el siguiente cliente entra normal.
TEST_F(ServerFlowTest, DisconnectDuringJoinKeepsServerAlive) {
    const char* port = "48012";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    {
        auto ghost = connect_client(port);
        ghost->send_create_game(CreateGame{
                .player_name = "fantasma",
                .game_name = "fantasma",
                .map_name = DEFAULT_MAP_NAME,
        });
        // Se va sin leer la JoinResponse: el game loop puede estar por
        // responderle cuando el socket ya cerro.
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    auto client = connect_client(port);
    EXPECT_TRUE(create_client(*client, "sobreviviente", "partida-viva"));
    EXPECT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Dos partidas creadas en el mismo server viven en mundos independientes:
// cada cliente ve solo a su propia partida, no a la otra.
TEST_F(ServerFlowTest, MatchesAreIndependent) {
    const char* port = "48013";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "jugador_a", "partida-a"));
    ASSERT_TRUE(create_client(*client_b, "jugador_b", "partida-b"));

    // Cada uno se mueve en su partida: los snapshots no se mezclan.
    ASSERT_TRUE(move_and_read_snapshot(*client_a));
    ASSERT_TRUE(move_and_read_snapshot(*client_b));

    client_a->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});
    ASSERT_EQ(client_a->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);
    WorldSnapshot snapshot_a = client_a->receive_world_snapshot();
    ASSERT_EQ(snapshot_a.players.size(), 1u);  // no ve al jugador de partida-b

    client_b->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);
    WorldSnapshot snapshot_b = client_b->receive_world_snapshot();
    ASSERT_EQ(snapshot_b.players.size(), 1u);  // no ve al jugador de partida-a

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// CREATE con un nombre de partida ya tomado no crea otra ni rompe la
// existente: responde INVALID_NAME y el match sigue siendo joinable.
TEST_F(ServerFlowTest, CreateWithDuplicateCodeIsRejected) {
    const char* port = "48014";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "primera", "repetida"));

    client_b->send_create_game(CreateGame{
            .player_name = "segunda",
            .game_name = "repetida",
            .map_name = DEFAULT_MAP_NAME,
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::INVALID_NAME);

    // La partida original sigue ahi: client_b puede unirse con JOIN.
    EXPECT_TRUE(join_client(*client_b, "segunda", "repetida"));

    // Ambos jugadores conviven en la misma partida.
    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}
