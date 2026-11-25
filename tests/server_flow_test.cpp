#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <future>
#include <iomanip>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <unistd.h>

#include "../server/src/client_handler/client_handler.h"
#include "../server/src/client_handler/game_command.h"
#include "../server/src/client_handler/lobby_command.h"
#include "../server/src/config/game_config_parser.h"
#include "../server/src/game/clients_monitor.h"
#include "../server/src/game/match.h"
#include "../server/src/persistence/save_repository.h"
#include "../server/src/users_monitor.h"

#include "client_protocol.h"
#include "server.h"

namespace {
const char* const USER_A = "alice";
const char* const USER_B = "bob";
}  // namespace

// Tests de FLUJO cliente<->servidor: un cliente que se conecta y manda algo,
// lo que pasa con stop() mientras hay clientes conectados, desconexiones
// abruptas, trafico concurrente de varios clientes y el lobby multiparto
// (CREATE crea partidas nuevas; JOIN entra a las existentes).
class ServerFlowTest: public ::testing::Test {
protected:
    std::map<std::string, std::string> invite_codes;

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
        if (client.receive_event_type() != ServerEventType::COMMUNITY_CENTER_STATUS) {
            return false;
        }
        client.receive_community_center_status();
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

    // Igual que el anterior, pero deja el snapshot en `snapshot` para poder
    // inspeccionar su contenido.
    bool read_world_snapshot(ClientProtocol& client, WorldSnapshot& snapshot) {
        if (client.receive_event_type() != ServerEventType::WORLD_SNAPSHOT) {
            return false;
        }
        snapshot = client.receive_world_snapshot();
        return true;
    }

    bool read_next_world_snapshot(ClientProtocol& client, WorldSnapshot& snapshot,
                                  int max_events = 100) {
        for (int i = 0; i < max_events; ++i) {
            const ServerEventType type = client.receive_event_type();
            switch (type) {
                case ServerEventType::WORLD_SNAPSHOT:
                    snapshot = client.receive_world_snapshot();
                    return true;
                case ServerEventType::JOIN_RESPONSE:
                    client.receive_join_response();
                    break;
                case ServerEventType::CHAT_BROADCAST:
                    client.receive_chat_message();
                    break;
                case ServerEventType::INVENTORY_UPDATE:
                    client.receive_inventory();
                    break;
                case ServerEventType::MULTIPLAYER_STATUS:
                    client.receive_multiplayer_status();
                    break;
                case ServerEventType::GAME_EVENTS:
                    client.receive_game_events();
                    break;
                case ServerEventType::COMMUNITY_CENTER_STATUS:
                    client.receive_community_center_status();
                    break;
                case ServerEventType::CHEST_CONTENTS:
                    client.receive_chest_contents();
                    break;
                default:
                    return false;
            }
        }
        return false;
    }

    bool wait_for_day_ending(ClientProtocol& client, uint8_t& day) {
        for (int i = 0; i < 100; ++i) {
            WorldSnapshot snapshot;
            if (!read_next_world_snapshot(client, snapshot)) {
                return false;
            }
            if (snapshot.is_day_ending) {
                day = snapshot.current_day;
                return true;
            }
        }
        return false;
    }

    bool wait_for_next_day(ClientProtocol& client, uint8_t previous_day) {
        for (int i = 0; i < 100; ++i) {
            WorldSnapshot snapshot;
            if (!read_next_world_snapshot(client, snapshot)) {
                return false;
            }
            if (!snapshot.is_day_ending &&
                snapshot.current_day == static_cast<uint8_t>(previous_day + 1)) {
                return true;
            }
        }
        return false;
    }

    bool force_day_end(const std::vector<ClientProtocol*>& clients) {
        uint8_t day = 0;
        for (ClientProtocol* client: clients) {
            client->send_cheat(Cheat{.type = CheatType::SET_HEALTH, .value = 0});
        }
        for (ClientProtocol* client: clients) {
            if (!wait_for_day_ending(*client, day)) {
                return false;
            }
        }
        for (ClientProtocol* client: clients) {
            client->send_end_day_ok();
        }
        for (ClientProtocol* client: clients) {
            if (!wait_for_next_day(*client, day)) {
                return false;
            }
        }
        return true;
    }

    bool force_day_end(ClientProtocol* client) {
        std::vector<ClientProtocol*> clients{client};
        return force_day_end(clients);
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
                       const std::string& game_code, const std::string& map_name = DEFAULT_MAP_NAME,
                       bool multiplayer = true, std::string username = "") {
        if (username.empty()) {
            username = player_name;
        }
        client.send_create_game(CreateGame{
                .username = username,
                .player_name = player_name,
                .appearance = {},
                .game_name = game_code,
                .map_name = map_name,
                .multiplayer = multiplayer,
        });
        if (client.receive_event_type() != ServerEventType::JOIN_RESPONSE) {
            return false;
        }
        const JoinResponse response = client.receive_join_response();
        if (response.status != JoinStatus::SUCCESS) {
            return false;
        }
        invite_codes[game_code] = response.game_code;
        return read_inventory(client);
    }

    std::string invite_code_for(const std::string& game_name) const {
        auto it = invite_codes.find(game_name);
        if (it == invite_codes.end()) {
            ADD_FAILURE() << "No hay invite_code registrado para '" << game_name << "'";
            return "";
        }
        return it->second;
    }

    // Une a un cliente a una partida YA existente (handshake con JOIN_GAME).
    bool join_client(ClientProtocol& client, const std::string& player_name,
                     const std::string& game_code, std::string username = "") {
        if (username.empty()) {
            username = player_name;
        }
        client.send_join_game(JoinGame{
                .username = username,
                .player_name = player_name,
                .appearance = {},
                .game_code = invite_code_for(game_code),
        });
        if (client.receive_event_type() != ServerEventType::JOIN_RESPONSE) {
            return false;
        }
        if (client.receive_join_response().status != JoinStatus::SUCCESS) {
            return false;
        }
        return read_inventory(client);
    }

    // Devuelve el proximo inventario, consumiendo los snapshots que llegan
    // mientras tanto. Corta tras `max_events` para que un test que falla no se
    // cuelgue.
    std::optional<Inventory> read_next_inventory(ClientProtocol& client, int max_events = 100) {
        for (int i = 0; i < max_events; ++i) {
            const ServerEventType type = client.receive_event_type();
            if (type == ServerEventType::WORLD_SNAPSHOT) {
                client.receive_world_snapshot();
            } else if (type == ServerEventType::JOIN_RESPONSE) {
                client.receive_join_response();
            } else if (type == ServerEventType::COMMUNITY_CENTER_STATUS) {
                client.receive_community_center_status();
            } else if (type == ServerEventType::INVENTORY_UPDATE) {
                return client.receive_inventory();
            } else {
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    // Devuelve el proximo chat, consumiendo los snapshots que llegan mientras
    // tanto. Corta tras `max_events` para que un test que falla no se cuelgue.
    std::optional<ChatMessage> read_next_chat(ClientProtocol& client, int max_events = 100) {
        for (int i = 0; i < max_events; ++i) {
            const ServerEventType type = client.receive_event_type();
            if (type == ServerEventType::WORLD_SNAPSHOT) {
                client.receive_world_snapshot();
            } else if (type == ServerEventType::JOIN_RESPONSE) {
                client.receive_join_response();
            } else if (type == ServerEventType::COMMUNITY_CENTER_STATUS) {
                client.receive_community_center_status();
            } else if (type == ServerEventType::CHAT_BROADCAST) {
                return client.receive_chat_message();
            } else {
                return std::nullopt;
            }
        }
        return std::nullopt;
    }

    // Lee chats hasta recibir `final_chat` (incluido), ignorando snapshots.
    // El test usa un chat publico final para saber que ya recibio todo lo
    // anterior. Si un chat que no debia llegar se hubiera entregado, apareceria
    // antes.
    std::vector<ChatMessage> read_chats_until_final_chat(ClientProtocol& client,
                                                         const std::string& final_chat,
                                                         int max_events = 100) {
        std::vector<ChatMessage> chats;
        for (int i = 0; i < max_events; ++i) {
            const ServerEventType type = client.receive_event_type();
            if (type == ServerEventType::WORLD_SNAPSHOT) {
                client.receive_world_snapshot();
            } else if (type == ServerEventType::JOIN_RESPONSE) {
                client.receive_join_response();
            } else if (type == ServerEventType::COMMUNITY_CENTER_STATUS) {
                client.receive_community_center_status();
            } else if (type == ServerEventType::CHAT_BROADCAST) {
                const ChatMessage chat = client.receive_chat_message();
                chats.push_back(chat);
                if (chat.message == final_chat) {
                    return chats;
                }
            } else {
                return chats;
            }
        }
        return chats;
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
    const char* port = "48054";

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

// El uso de una herramienta tambien se broadcast: B ve el `current_action`
// de A aunque no haya sido el que mando el comando.
TEST_F(ServerFlowTest, UseToolActionIsBroadcastToOtherClients) {
    const char* port = "48055";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "cliente_a", "casa"));
    ASSERT_TRUE(join_client(*client_b, "cliente_b", "casa"));

    // El server valida la celda que pide el cliente contra INTERACTION_REACH, asi
    // que la accion tiene que apuntar a algo alcanzable: el jugador spawnea en
    // (8.5, 8.5), de modo que el centro de la celda de abajo esta a un tile.
    client_a->send_action(Action{.type = ActionType::USE_TOOL,
                                 .target_x = 8.5f,
                                 .target_y = 9.5f,
                                 .target_entity_id = 0,
                                 .item_slot = 0});

    bool found = false;
    for (int i = 0; i < 10 && !found; ++i) {
        WorldSnapshot snapshot;
        if (!read_world_snapshot(*client_b, snapshot)) {
            continue;
        }
        for (const PlayerSnapshot& player: snapshot.players) {
            // cppcheck-suppress useStlAlgorithm
            if (player.current_action == static_cast<uint8_t>(PlayerAction::USE_TOOL)) {
                found = true;
                break;
            }
        }
    }

    EXPECT_TRUE(found);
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
    Match match(*initial_map, "codigo", "COD123", DEFAULT_MAP_NAME);
    match.start();

    Queue<LobbyCommand> test_queue;
    auto [server_side, client_side] = make_socket_pair(port);
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, test_queue);
    handler->start();  // en produccion lo hace el lobby (accept_client)
    ASSERT_EQ(match.reserve_client(handler, "bruno", ""), JoinStatus::SUCCESS);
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
    Match match(*initial_map, "codigo", "COD123", DEFAULT_MAP_NAME);
    match.start();

    Queue<LobbyCommand> test_queue;
    auto [server_side, client_side] = make_socket_pair(port);
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, test_queue);
    handler->start();  // en produccion lo hace el lobby (accept_client)
    ASSERT_EQ(match.reserve_client(handler, "bruno", ""), JoinStatus::SUCCESS);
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
// CLIENTS MONITOR (reservas de join por partida)
// ============================================================

TEST_F(ServerFlowTest, ClientsMonitorPendingJoinReservesName) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.multiplayer = true;

    ClientsMonitor monitor(match_queue, save, "");

    auto [server_a, client_a] = make_socket_pair("48100");
    auto handler_a = std::make_unique<ClientHandler>(std::move(server_a), 1, handler_queue);
    ASSERT_EQ(monitor.reserve_client(handler_a, "user_alice", "alice"), JoinStatus::SUCCESS);
    EXPECT_TRUE(monitor.has_player_name("alice"));

    auto [server_b, client_b] = make_socket_pair("48101");
    auto handler_b = std::make_unique<ClientHandler>(std::move(server_b), 2, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler_b, "user_bob", "alice"),
              JoinStatus::PLAYER_NAME_TAKEN);

    client_a.close();
    client_b.close();
}

TEST_F(ServerFlowTest, ClientsMonitorFailedJoinReleasesReservation) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.multiplayer = true;

    ClientsMonitor monitor(match_queue, save, "");

    auto [server_a, client_a] = make_socket_pair("48102");
    auto handler_a = std::make_unique<ClientHandler>(std::move(server_a), 1, handler_queue);
    ASSERT_EQ(monitor.reserve_client(handler_a, "user_alice", "alice"), JoinStatus::SUCCESS);

    monitor.respond_join(1, JoinStatus::GAME_FULL, "alice", "user_alice", ServerMessage{});

    auto [server_b, client_b] = make_socket_pair("48103");
    auto handler_b = std::make_unique<ClientHandler>(std::move(server_b), 2, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler_b, "user_alice", "alice"), JoinStatus::SUCCESS);

    client_a.close();
    client_b.close();
}

TEST_F(ServerFlowTest, ClientsMonitorSuccessfulJoinConfirmsReservation) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.multiplayer = true;

    ClientsMonitor monitor(match_queue, save, "");

    auto [server_a, client_a] = make_socket_pair("48104");
    auto handler_a = std::make_unique<ClientHandler>(std::move(server_a), 1, handler_queue);
    ASSERT_EQ(monitor.reserve_client(handler_a, "user_alice", "alice"), JoinStatus::SUCCESS);

    monitor.respond_join(1, JoinStatus::SUCCESS, "alice", "user_alice", ServerMessage{});

    EXPECT_TRUE(monitor.has_player_name("alice"));
    EXPECT_EQ(monitor.client_count(), 1u);

    auto [server_b, client_b] = make_socket_pair("48105");
    auto handler_b = std::make_unique<ClientHandler>(std::move(server_b), 2, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler_b, "user_bob", "alice"),
              JoinStatus::PLAYER_NAME_TAKEN);
    EXPECT_EQ(monitor.reserve_client(handler_b, "user_bob", "bob"), JoinStatus::SUCCESS);

    client_a.close();
    client_b.close();
}

TEST_F(ServerFlowTest, ClientsMonitorPendingJoinsCountTowardsCapacity) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.multiplayer = true;
    const std::size_t capacity = GameConfig{}.session.max_players;

    ClientsMonitor monitor(match_queue, save, "");

    for (std::size_t i = 0; i < capacity; ++i) {
        const std::string port = std::to_string(49110 + static_cast<int>(i));
        auto [server_side, client_side] = make_socket_pair(port.c_str());
        auto handler = std::make_unique<ClientHandler>(std::move(server_side),
                                                       static_cast<uint32_t>(i + 1), handler_queue);
        ASSERT_EQ(monitor.reserve_client(handler, "user" + std::to_string(i),
                                         "player" + std::to_string(i)),
                  JoinStatus::SUCCESS);
        client_side.close();
    }

    const std::string port = std::to_string(49110 + static_cast<int>(capacity));
    auto [server_side, client_side] = make_socket_pair(port.c_str());
    auto overflow = std::make_unique<ClientHandler>(
            std::move(server_side), static_cast<uint32_t>(capacity + 1), handler_queue);
    EXPECT_EQ(monitor.reserve_client(overflow, "user_overflow", "overflow"), JoinStatus::GAME_FULL);
    client_side.close();
}

TEST_F(ServerFlowTest, ClientsMonitorSingleplayerOnlyAllowsOwner) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.owner_username = "alice";
    save.owner_name = "alice";
    save.multiplayer = false;

    ClientsMonitor monitor(match_queue, save, "alice");

    auto [server_side, client_side] = make_socket_pair("48120");
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler, "bob", "bob"), JoinStatus::NOT_AUTHORIZED);
    EXPECT_EQ(monitor.reserve_client(handler, "bob", "alice"), JoinStatus::NOT_AUTHORIZED);
    EXPECT_EQ(monitor.reserve_client(handler, "alice", "alice"), JoinStatus::SUCCESS);
    client_side.close();
}

TEST_F(ServerFlowTest, ClientsMonitorMultiplayerRejectsImpersonation) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.owner_username = "alice";
    save.owner_name = "alice";
    save.multiplayer = true;

    PlayerSave owner;
    owner.username = "alice";
    owner.name = "alice";
    save.players.push_back(owner);

    ClientsMonitor monitor(match_queue, save, "alice");

    auto [server_side, client_side] = make_socket_pair("48121");
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler, "bob", "alice"), JoinStatus::NOT_AUTHORIZED);
    EXPECT_EQ(monitor.reserve_client(handler, "", "alice"), JoinStatus::NOT_AUTHORIZED);
    EXPECT_EQ(monitor.reserve_client(handler, "bob", "bob"), JoinStatus::SUCCESS);
    client_side.close();
}

TEST_F(ServerFlowTest, ClientsMonitorReapReleasesPendingReservation) {
    Queue<GameCommand> match_queue;
    Queue<LobbyCommand> handler_queue;
    GameSave save;
    save.multiplayer = true;

    ClientsMonitor monitor(match_queue, save, "");

    auto [server_side, client_side] = make_socket_pair("48122");
    auto handler = std::make_unique<ClientHandler>(std::move(server_side), 1, handler_queue);
    handler->start();
    ASSERT_EQ(monitor.reserve_client(handler, "alice", "alice"), JoinStatus::SUCCESS);

    client_side.close();

    std::vector<std::unique_ptr<ClientHandler>> dead;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (dead.empty() && std::chrono::steady_clock::now() < deadline) {
        dead = monitor.reap_dead();
        if (dead.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
    ASSERT_FALSE(dead.empty());
    for (auto& reaped: dead) {
        reaped->stop();
        reaped->join();
    }

    auto [server_b, client_b] = make_socket_pair("48123");
    auto handler_b = std::make_unique<ClientHandler>(std::move(server_b), 2, handler_queue);
    EXPECT_EQ(monitor.reserve_client(handler_b, "alice", "alice"), JoinStatus::SUCCESS);
    client_b.close();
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

    client->send_join_game(JoinGame{.username = "bruno",
                                    .player_name = "bruno",
                                    .appearance = {},
                                    .game_code = "otro-codigo"});
    ASSERT_EQ(client->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client->receive_join_response().status, JoinStatus::GAME_NOT_FOUND);

    // Reintenta creando una partida propia y sigue funcionando.
    EXPECT_TRUE(create_client(*client, "bruno", "granja"));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un nombre vacio se rechaza con INVALID_NAME sin sacar al cliente del lobby:
// puede reintentar con un nombre valido (sin soft-lock).
TEST_F(ServerFlowTest, JoinWithEmptyNameIsRejected) {
    const char* port = "48011";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    ASSERT_TRUE(create_client(*client_a, "ana", "granja"));

    client_b->send_join_game(JoinGame{.username = "user_b",
                                      .player_name = "",
                                      .appearance = {},
                                      .game_code = invite_code_for("granja")});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::INVALID_NAME);

    // El rechazo no lo saca del lobby: puede reintentar con un nombre valido
    // (ademas se cubre que un nombre de 1 caracter es aceptado).
    EXPECT_TRUE(join_client(*client_b, "z", "granja"));

    // El rechazo no afecta al que ya estaba: sigue jugando.
    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un comando de partida enviado desde el lobby se descarta completo: no
// desincroniza el stream y el cliente puede crear su partida despues.
TEST_F(ServerFlowTest, GameCommandInLobbyIsDiscardedWithoutDesync) {
    const char* port = "48124";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    client->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});

    ASSERT_TRUE(create_client(*client, "bruno", "partida-lobby"));
    EXPECT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un comando de lobby enviado desde una partida se descarta completo: no
// desincroniza el stream y el jugador sigue recibiendo snapshots.
TEST_F(ServerFlowTest, LobbyCommandInGameIsDiscardedWithoutDesync) {
    const char* port = "48125";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    ASSERT_TRUE(create_client(*client, "bruno", "partida-game"));

    client->send_list_games("bruno");
    EXPECT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un nombre activo no se puede reclamar bajo ningun concepto: la sesion de ese
// personaje ya esta ocupada, aunque quien intenta entrar tenga su mismo usuario.
TEST_F(ServerFlowTest, ActivePlayerNameIsTakenEvenWithSameUser) {
    const char* port = "48023";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    ASSERT_TRUE(create_client(*client_a, "ana", "granja", DEFAULT_MAP_NAME, true, "ana_user"));

    // Mismo usuario ya conectado da USER_ALREADY_CONNECTED
    client_b->send_join_game(JoinGame{.username = "ana_user",
                                      .player_name = "ana",
                                      .appearance = {},
                                      .game_code = invite_code_for("granja")});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::USER_ALREADY_CONNECTED);

    // Otro usuario intentando usar el nombre de personaje activo da PLAYER_NAME_TAKEN
    client_b->send_join_game(JoinGame{.username = "other_user",
                                      .player_name = "ana",
                                      .appearance = {},
                                      .game_code = invite_code_for("granja")});
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::PLAYER_NAME_TAKEN);

    // Sigue en el lobby y puede entrar con un nombre libre.
    EXPECT_TRUE(join_client(*client_b, "beto", "granja"));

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
                .username = "fantasma",
                .player_name = "fantasma",
                .appearance = {},
                .game_name = "fantasma",
                .map_name = DEFAULT_MAP_NAME,
                .multiplayer = false,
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
// existente: responde GAME_ALREADY_EXISTS y el match sigue siendo joinable.
TEST_F(ServerFlowTest, CreateWithDuplicateCodeIsRejected) {
    const char* port = "48014";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "primera", "repetida"));

    client_b->send_create_game(CreateGame{
            .username = "segunda_user",
            .player_name = "segunda",
            .appearance = {},
            .game_name = "repetida",
            .map_name = DEFAULT_MAP_NAME,
            .multiplayer = false,
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client_b->receive_join_response().status, JoinStatus::GAME_ALREADY_EXISTS);

    // La partida original sigue ahi: client_b puede unirse con JOIN.
    EXPECT_TRUE(join_client(*client_b, "segunda", "repetida"));

    // Ambos jugadores conviven en la misma partida.
    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Con la partida llena, la validacion de nombre/usuario tiene prioridad sobre la
// capacidad: un nombre activo sigue dando PLAYER_NAME_TAKEN y un personaje
// desconectado con usuario ajeno sigue dando NOT_AUTHORIZED. Solo un nombre
// nuevo (o el duenio con su usuario) llega a evaluar la capacidad.
TEST_F(ServerFlowTest, FullMatchValidatesNameBeforeCapacity) {
    const char* port = "48022";
    constexpr int kPlayers = 8;  // GameConfig{}.session.max_players

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    std::vector<std::unique_ptr<ClientProtocol>> clients;
    clients.reserve(kPlayers);
    for (int i = 0; i < kPlayers; ++i) {
        clients.push_back(connect_client(port));
    }

    ASSERT_TRUE(
            create_client(*clients[0], "p0", "partida-llena", DEFAULT_MAP_NAME, true, "p0_user"));
    for (int i = 1; i < kPlayers; ++i) {
        ASSERT_TRUE(join_client(*clients[i], "p" + std::to_string(i), "partida-llena",
                                "user_p" + std::to_string(i)));
    }

    auto extra = connect_client(port);

    // Mismo usuario ya conectado: la sesion ya esta ocupada.
    extra->send_join_game(JoinGame{
            .username = "p0_user",
            .player_name = "p0",
            .appearance = {},
            .game_code = invite_code_for("partida-llena"),
    });
    ASSERT_EQ(extra->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(extra->receive_join_response().status, JoinStatus::USER_ALREADY_CONNECTED);

    // Nombre nuevo: recien ahora importa que no haya lugar.
    extra->send_join_game(JoinGame{
            .username = "recien_llegado_user",
            .player_name = "recien-llegado",
            .appearance = {},
            .game_code = invite_code_for("partida-llena"),
    });
    ASSERT_EQ(extra->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(extra->receive_join_response().status, JoinStatus::GAME_FULL);

    // Se desconecta p1. Mientras el reaping no lo libere, el nombre sigue
    // activo y da PLAYER_NAME_TAKEN. Una vez libre, el usuario ajeno da
    // NOT_AUTHORIZED incluso con la sala llena (la identidad va antes).
    clients[1].reset();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    JoinStatus status = JoinStatus::PLAYER_NAME_TAKEN;
    while (std::chrono::steady_clock::now() < deadline) {
        extra->send_join_game(JoinGame{
                .username = "otro_user",
                .player_name = "p1",
                .appearance = {},
                .game_code = invite_code_for("partida-llena"),
        });
        ASSERT_EQ(extra->receive_event_type(), ServerEventType::JOIN_RESPONSE);
        status = extra->receive_join_response().status;
        if (status == JoinStatus::NOT_AUTHORIZED) {
            break;
        }
        EXPECT_EQ(status, JoinStatus::PLAYER_NAME_TAKEN);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    EXPECT_EQ(status, JoinStatus::NOT_AUTHORIZED);

    // La recuperacion del personaje con el usuario correcto ya esta cubierta por
    // UserBCannotImpersonatePlayerA; no se repite aca para no depender del
    // instante exacto en que el GameLoop procesa el PlayerLeft.

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(10)));
}

// Cambiar de slot devuelve el inventario completo con el nuevo
// `equipped_slot`, para que el cliente pueda actualizar la hotbar.
TEST_F(ServerFlowTest, SelectSlotSendsInventoryWithEquippedSlot) {
    const char* port = "48126";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);
    ASSERT_TRUE(create_client(*client, "ana", "hotbar-slot"));

    client->send_action(Action{.type = ActionType::SELECT_SLOT,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = 0,
                               .item_slot = 3});

    const std::optional<Inventory> inventory = read_next_inventory(*client);
    ASSERT_TRUE(inventory.has_value());
    EXPECT_EQ(inventory->equipped_slot, 3u);
    EXPECT_EQ(inventory->slots.size(), 9u);

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// ============================================================
// CHAT
// ============================================================

// Para comprobar que un chat no llego sin usar timeouts, los tests mandan un
// chat publico final y leen hasta encontrarlo. No es un mensaje especial del
// protocolo: es un chat normal que el test usa para saber que ya se proceso
// todo lo anterior.

// Un mensaje publico llega a todos los jugadores de la partida, incluido el
// emisor, con el nombre real que el servidor conoce (no el que manda el cliente).
TEST_F(ServerFlowTest, PublicChatReachesAllPlayersWithRealSender) {
    const char* port = "48015";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    auto client_c = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "ana", "chat-publico"));
    ASSERT_TRUE(join_client(*client_b, "beto", "chat-publico"));
    ASSERT_TRUE(join_client(*client_c, "caro", "chat-publico"));

    client_a->send_chat_message(ChatMessage{
            .type = ChatMessageType::PUBLIC,
            .sender_name = "admin",
            .target_name = "",
            .message = "Hola, gente!",
    });

    for (ClientProtocol* client: {client_a.get(), client_b.get(), client_c.get()}) {
        std::optional<ChatMessage> chat = read_next_chat(*client);
        ASSERT_TRUE(chat.has_value());
        EXPECT_EQ(chat->type, ChatMessageType::PUBLIC);
        EXPECT_EQ(chat->sender_name, "ana");
        EXPECT_EQ(chat->target_name, "");
        EXPECT_EQ(chat->message, "Hola, gente!");
    }

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un privado llega solo al destinatario y al emisor: el emisor recibe de vuelta
// su propio mensaje. El tercer jugador no lo ve. Para comprobarlo sin timeouts,
// A manda despues un chat publico final y C lee hasta encontrarlo: si el privado
// se hubiera filtrado, apareceria antes.
TEST_F(ServerFlowTest, PrivateChatOnlyReachesTargetAndSender) {
    const char* port = "48016";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    auto client_c = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "ana", "chat-privado"));
    ASSERT_TRUE(join_client(*client_b, "beto", "chat-privado"));
    ASSERT_TRUE(join_client(*client_c, "caro", "chat-privado"));

    client_a->send_chat_message(ChatMessage{
            .type = ChatMessageType::PRIVATE,
            .sender_name = "admin",
            .target_name = "@beto",
            .message = "vamos a las mazmorras?",
    });

    std::optional<ChatMessage> sender_copy = read_next_chat(*client_a);
    ASSERT_TRUE(sender_copy.has_value());
    EXPECT_EQ(sender_copy->type, ChatMessageType::PRIVATE);
    EXPECT_EQ(sender_copy->sender_name, "ana");
    EXPECT_EQ(sender_copy->target_name, "beto");
    EXPECT_EQ(sender_copy->message, "vamos a las mazmorras?");

    std::optional<ChatMessage> received = read_next_chat(*client_b);
    ASSERT_TRUE(received.has_value());
    EXPECT_EQ(received->type, ChatMessageType::PRIVATE);
    EXPECT_EQ(received->sender_name, "ana");
    EXPECT_EQ(received->target_name, "beto");
    EXPECT_EQ(received->message, "vamos a las mazmorras?");

    // A manda un chat publico final. Cuando C lo recibe, ya se proceso todo lo
    // anterior; si el privado se hubiera filtrado, apareceria antes.
    const std::string final_chat = "fin de la prueba de privados";
    client_a->send_chat_message(ChatMessage{
            .type = ChatMessageType::PUBLIC,
            .sender_name = "",
            .target_name = "",
            .message = final_chat,
    });

    const std::vector<ChatMessage> chats_c = read_chats_until_final_chat(*client_c, final_chat);
    ASSERT_FALSE(chats_c.empty());
    EXPECT_EQ(chats_c.back().message, final_chat);
    EXPECT_EQ(chats_c.size(), 1u);
    for (const ChatMessage& chat: chats_c) {
        EXPECT_NE(chat.type, ChatMessageType::PRIVATE);
        EXPECT_NE(chat.message, "vamos a las mazmorras?");
    }

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un privado a un jugador que no esta conectado no se entrega y responde con
// un aviso del sistema al remitente.
TEST_F(ServerFlowTest, PrivateChatToNotConnectedPlayerGetsSystemInfo) {
    const char* port = "48017";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    ASSERT_TRUE(create_client(*client_a, "ana", "chat-offline"));

    client_a->send_chat_message(ChatMessage{
            .type = ChatMessageType::PRIVATE,
            .sender_name = "",
            .target_name = "@fantasma",
            .message = "estas por ahi?",
    });

    std::optional<ChatMessage> response = read_next_chat(*client_a);
    ASSERT_TRUE(response.has_value());
    EXPECT_EQ(response->type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(response->message.find("no esta conectado"), std::string::npos);

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un mensaje publico no cruza partidas: solo lo ven los jugadores de su match.
// Para comprobarlo sin timeouts, B manda un chat publico final en su partida;
// si el mensaje de A se hubiera filtrado, apareceria antes en `chats_b`.
TEST_F(ServerFlowTest, PublicChatStaysInItsMatch) {
    const char* port = "48018";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    ASSERT_TRUE(create_client(*client_a, "ana", "partida-chat-a"));
    ASSERT_TRUE(create_client(*client_b, "beto", "partida-chat-b"));

    client_a->send_chat_message(ChatMessage{
            .type = ChatMessageType::PUBLIC,
            .sender_name = "",
            .target_name = "",
            .message = "solo para partida a",
    });

    // B manda un chat publico final en su propia partida. Si el de A se hubiera
    // filtrado, apareceria antes que este en `chats_b`.
    const std::string final_chat = "fin de la prueba de partida b";
    client_b->send_chat_message(ChatMessage{
            .type = ChatMessageType::PUBLIC,
            .sender_name = "",
            .target_name = "",
            .message = final_chat,
    });

    const std::vector<ChatMessage> chats_b = read_chats_until_final_chat(*client_b, final_chat);
    ASSERT_FALSE(chats_b.empty());
    EXPECT_EQ(chats_b.back().message, final_chat);
    EXPECT_EQ(chats_b.size(), 1u);
    for (const ChatMessage& chat: chats_b) {
        EXPECT_NE(chat.message, "solo para partida a");
    }

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// ============================================================
// IDENTIDAD Y CONTROL DE ACCESO
// ============================================================

// Usuario B no ve en ListGames las partidas de Usuario A (tanto en RAM como en disco).
TEST_F(ServerFlowTest, UserBCannotSeeGameOfUserAInListGames) {
    const char* port = "48019";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    const std::string username_a = "alice";
    const std::string username_b = "bob";

    ASSERT_TRUE(create_client(*client_a, "alice", "partida-alice", DEFAULT_MAP_NAME, false,
                              username_a));

    // Client B consulta partidas con username_b
    client_b->send_list_games(username_b);
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::GAME_LIST);
    GameList list_b = client_b->receive_game_list();
    EXPECT_TRUE(list_b.games.empty());

    // Client A (otra conexion del mismo duenio en el lobby) consulta partidas con username_a y ve
    // su partida
    auto client_a_lobby = connect_client(port);
    client_a_lobby->send_list_games(username_a);
    ASSERT_EQ(client_a_lobby->receive_event_type(), ServerEventType::GAME_LIST);
    GameList list_a = client_a_lobby->receive_game_list();
    ASSERT_EQ(list_a.games.size(), 1u);
    EXPECT_EQ(list_a.games[0].game_name, "partida-alice");

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Usuario B no puede unirse a la partida Singleplayer de Usuario A.
TEST_F(ServerFlowTest, UserBCannotJoinSingleplayerOfUserA) {
    const char* port = "48020";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    const std::string username_a = "alice";
    const std::string username_b = "bob";

    // Client A crea una partida Singleplayer (multiplayer = false)
    ASSERT_TRUE(create_client(*client_a, "alice", "singleplayer-a", DEFAULT_MAP_NAME, false,
                              username_a));

    // Client B intenta unirse con otro nombre por codigo a singleplayer -> GAME_NOT_FOUND
    client_b->send_join_game(JoinGame{
            .username = username_b,
            .player_name = "bob",
            .appearance = {},
            .game_code = invite_code_for("singleplayer-a"),
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res_bob = client_b->receive_join_response();
    EXPECT_EQ(res_bob.status, JoinStatus::GAME_NOT_FOUND);

    // Client B intenta unirse con el nombre del duenio pero con otro user por codigo a singleplayer
    // -> GAME_NOT_FOUND
    client_b->send_join_game(JoinGame{
            .username = username_b,
            .player_name = "alice",
            .appearance = {},
            .game_code = invite_code_for("singleplayer-a"),
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res_alice = client_b->receive_join_response();
    EXPECT_EQ(res_alice.status, JoinStatus::GAME_NOT_FOUND);

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// Un join no autorizado a una partida guardada no debe dejar un Match zombi
// corriendo en memoria.
TEST_F(ServerFlowTest, UnauthorizedJoinToLoadedSaveDoesNotCreateMatch) {
    const char* port = "48240";

    MapRegistry maps(TEST_MAPS_DIR);
    const Map* initial_map = maps.find(DEFAULT_MAP_NAME);
    ASSERT_NE(initial_map, nullptr);

    MatchesMonitor monitor;

    Queue<LobbyCommand> test_queue;
    auto [server_side, client_side] = make_socket_pair(port);
    monitor.add_lobby_client(
            1, std::make_unique<ClientHandler>(std::move(server_side), 1, test_queue));

    GameSave saved;
    saved.game_name = "guardada-single";
    saved.invite_code = "LOAD01";
    saved.map_id = DEFAULT_MAP_NAME;
    saved.owner_username = "alice";
    saved.owner_name = "alice";
    saved.multiplayer = false;
    PlayerSave owner;
    owner.username = "alice";
    owner.name = "alice";
    saved.players.push_back(owner);

    const JoinGame payload{.username = "bob",
                           .player_name = "bob",
                           .appearance = {},
                           .game_code = saved.invite_code};

    auto candidate = std::make_unique<Match>(*initial_map, saved.game_name, saved.invite_code,
                                             saved.map_id, nullptr, saved, saved.owner_username);
    const JoinStatus status = monitor.join_loaded_match(1, payload, candidate);
    EXPECT_EQ(status, JoinStatus::NOT_AUTHORIZED);
    EXPECT_FALSE(monitor.has_match(saved.game_name));
    EXPECT_FALSE(monitor.has_invite_code(saved.invite_code));

    client_side.close();
    monitor.stop_all();
    monitor.join_all();
}

TEST_F(ServerFlowTest, JoinLoadedMatchByNameWhenAlreadyActiveJoinsExistingMatch) {
    const char* port1 = "48241";
    const char* port2 = "48242";

    MapRegistry maps(TEST_MAPS_DIR);
    const Map* initial_map = maps.find(DEFAULT_MAP_NAME);
    ASSERT_NE(initial_map, nullptr);

    MatchesMonitor monitor;

    Queue<LobbyCommand> test_queue;
    auto [server1, client1] = make_socket_pair(port1);
    auto [server2, client2] = make_socket_pair(port2);

    monitor.add_lobby_client(1, std::make_unique<ClientHandler>(std::move(server1), 1, test_queue));
    monitor.add_lobby_client(2, std::make_unique<ClientHandler>(std::move(server2), 2, test_queue));

    GameSave saved;
    saved.game_name = "partida-multi";
    saved.invite_code = "INVITE01";
    saved.map_id = DEFAULT_MAP_NAME;
    saved.owner_username = "alice";
    saved.owner_name = "alice";
    saved.multiplayer = true;

    PlayerSave p1;
    p1.username = "alice";
    p1.name = "alice";
    saved.players.push_back(p1);

    PlayerSave p2;
    p2.username = "bob";
    p2.name = "bob";
    saved.players.push_back(p2);

    // Cliente 1 carga la partida guardada con su propio candidato
    const JoinGame payload1{.username = "alice",
                            .player_name = "alice",
                            .appearance = {},
                            .game_code = saved.game_name};

    auto candidate1 = std::make_unique<Match>(*initial_map, saved.game_name, saved.invite_code,
                                              saved.map_id, nullptr, saved, saved.owner_username);
    JoinStatus status1 = monitor.join_loaded_match(1, payload1, candidate1);
    ASSERT_EQ(status1, JoinStatus::SUCCESS);
    ASSERT_TRUE(monitor.has_match(saved.game_name));
    // candidate1 fue movido al monitor (es nullptr ahora)
    EXPECT_EQ(candidate1, nullptr);

    // Cliente 2 intenta unirse con su propio candidato: la partida ya está activa por nombre.
    // El candidato sobrante no debe haberse movido al monitor, se destruye aquí afuera del lock.
    const JoinGame payload2{.username = "bob",
                            .player_name = "bob",
                            .appearance = {},
                            .game_code = saved.game_name};

    auto candidate2 = std::make_unique<Match>(*initial_map, saved.game_name, saved.invite_code,
                                              saved.map_id, nullptr, saved, saved.owner_username);
    JoinStatus status2 = monitor.join_loaded_match(2, payload2, candidate2);
    EXPECT_EQ(status2, JoinStatus::SUCCESS);
    // candidate2 no fue movido: sigue siendo no nulo (se destruye aquí, fuera del lock)
    EXPECT_NE(candidate2, nullptr);

    client1.close();
    client2.close();
    monitor.stop_all();
    monitor.join_all();
}

TEST_F(ServerFlowTest, ConcurrentJoinLoadedMatchOnlyOneCreatesMatchOtherJoins) {
    const char* port1 = "48251";
    const char* port2 = "48252";

    MapRegistry maps(TEST_MAPS_DIR);
    const Map* initial_map = maps.find(DEFAULT_MAP_NAME);
    ASSERT_NE(initial_map, nullptr);

    MatchesMonitor monitor;

    Queue<LobbyCommand> test_queue;
    auto [server1, client1] = make_socket_pair(port1);
    auto [server2, client2] = make_socket_pair(port2);

    monitor.add_lobby_client(1, std::make_unique<ClientHandler>(std::move(server1), 1, test_queue));
    monitor.add_lobby_client(2, std::make_unique<ClientHandler>(std::move(server2), 2, test_queue));

    GameSave saved;
    saved.game_name = "partida-concurrente";
    saved.invite_code = "CONC01";
    saved.map_id = DEFAULT_MAP_NAME;
    saved.owner_username = "alice";
    saved.owner_name = "alice";
    saved.multiplayer = true;

    PlayerSave p1;
    p1.username = "alice";
    p1.name = "alice";
    saved.players.push_back(p1);

    PlayerSave p2;
    p2.username = "bob";
    p2.name = "bob";
    saved.players.push_back(p2);

    const JoinGame payload1{.username = "alice",
                            .player_name = "alice",
                            .appearance = {},
                            .game_code = saved.game_name};
    const JoinGame payload2{.username = "bob",
                            .player_name = "bob",
                            .appearance = {},
                            .game_code = saved.game_name};

    auto candidate1 = std::make_unique<Match>(*initial_map, saved.game_name, saved.invite_code,
                                              saved.map_id, nullptr, saved, saved.owner_username);
    auto candidate2 = std::make_unique<Match>(*initial_map, saved.game_name, saved.invite_code,
                                              saved.map_id, nullptr, saved, saved.owner_username);

    std::promise<void> ready_promise;
    std::shared_future<void> ready_future(ready_promise.get_future());

    JoinStatus status1 = JoinStatus::GAME_NOT_FOUND;
    JoinStatus status2 = JoinStatus::GAME_NOT_FOUND;

    std::thread t1([&]() {
        ready_future.wait();
        status1 = monitor.join_loaded_match(1, payload1, candidate1);
    });

    std::thread t2([&]() {
        ready_future.wait();
        status2 = monitor.join_loaded_match(2, payload2, candidate2);
    });

    ready_promise.set_value();
    t1.join();
    t2.join();

    EXPECT_EQ(status1, JoinStatus::SUCCESS);
    EXPECT_EQ(status2, JoinStatus::SUCCESS);
    EXPECT_TRUE(monitor.has_match(saved.game_name));

    // Exactamente uno de los dos candidatos fue movido al mapa interno y el otro sobrevivió intacto
    const bool candidate1_moved = (candidate1 == nullptr);
    const bool candidate2_moved = (candidate2 == nullptr);
    EXPECT_TRUE(candidate1_moved ^ candidate2_moved);

    client1.close();
    client2.close();
    monitor.stop_all();
    monitor.join_all();
}

TEST_F(ServerFlowTest, ClientFailingJoinStaysInLobbyAndCanJoinAnotherGame) {
    const char* port = "48253";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    const std::string username = "carlos";

    auto client = connect_client(port);
    ASSERT_NE(client, nullptr);

    // Intenta unirse a un código inexistente: debe fallar con GAME_NOT_FOUND
    client->send_join_game(JoinGame{
            .username = username,
            .player_name = "carlos",
            .appearance = {},
            .game_code = "INEXISTENTE",
    });
    ASSERT_EQ(client->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    const JoinResponse fail_resp = client->receive_join_response();
    EXPECT_EQ(fail_resp.status, JoinStatus::GAME_NOT_FOUND);

    // Como sigue en el lobby y su sesión fue liberada correctamente (logout),
    // ahora debe poder crear una partida nueva sin recibir USER_ALREADY_CONNECTED
    ASSERT_TRUE(create_client(*client, "carlos", "partida-recuperada", DEFAULT_MAP_NAME, true,
                              username));

    client->close();
    server.stop();
    server.join();
}

// Usuario B no puede usurpar el personaje de Usuario A ingresando su nombre.
TEST_F(ServerFlowTest, UserBCannotImpersonatePlayerA) {
    const char* port = "48021";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    const std::string username_a = "alice";
    const std::string username_b = "bob";

    {
        auto client_a = connect_client(port);
        ASSERT_TRUE(create_client(*client_a, "alice", "multiplayer-a", DEFAULT_MAP_NAME, true,
                                  username_a));
        // Client A se desconecta; alice queda en pending_players
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(150));

    // Client B intenta usurpar a "alice" con username_b
    auto client_b = connect_client(port);
    client_b->send_join_game(JoinGame{
            .username = username_b,
            .player_name = "alice",
            .appearance = {},
            .game_code = invite_code_for("multiplayer-a"),
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res = client_b->receive_join_response();
    EXPECT_EQ(res.status, JoinStatus::NOT_AUTHORIZED);

    // Client A legitimo se reconecta con username_a y recupera a "alice"
    auto client_a_again = connect_client(port);
    EXPECT_TRUE(join_client(*client_a_again, "alice", "multiplayer-a", username_a));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

// ============================================================
// PERSISTENCIA Y REANUDACION
// ============================================================

// Crea una partida, apaga el server, lo vuelve a levantar con el mismo
// directorio de saves y reanuda la partida. Es el test que atrapa el
// use-after-move del load: antes del fix el join respondia GAME_NOT_FOUND
// porque el Match quedaba con game_code vacio.
TEST_F(ServerFlowTest, SaveAndResumeFromDisk) {
    const std::filesystem::path saves_dir = std::filesystem::temp_directory_path() /
                                            ("stardew_e2e_saves_" + std::to_string(::getpid()));
    std::filesystem::remove_all(saves_dir);

    const std::string username = USER_A;
    const std::string game_name = "mi-granja";
    std::string saved_invite_code;

    {
        const char* port1 = "48030";
        ServerApp server(port1, TEST_MAPS_DIR, saves_dir.string());
        server.start();

        auto client = connect_client(port1);
        ASSERT_TRUE(create_client(*client, "alice", game_name, DEFAULT_MAP_NAME, false, username));
        saved_invite_code = invite_code_for(game_name);
        ASSERT_TRUE(move_and_read_snapshot(*client));
        ASSERT_TRUE(force_day_end(client.get()));

        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    // Se guardo un save con nombre, y NO quedo el archivo fantasma ".toml".
    EXPECT_TRUE(std::filesystem::exists(saves_dir / (game_name + ".toml")));
    EXPECT_FALSE(std::filesystem::exists(saves_dir / ".toml"));

    const char* port2 = "48031";
    ServerApp server2(port2, TEST_MAPS_DIR, saves_dir.string());
    server2.start();

    auto client = connect_client(port2);

    // La partida guardada se lista con su nombre y duenio reales.
    client->send_list_games(username);
    ASSERT_EQ(client->receive_event_type(), ServerEventType::GAME_LIST);
    GameList list = client->receive_game_list();
    ASSERT_EQ(list.games.size(), 1u);
    EXPECT_EQ(list.games[0].game_name, game_name);
    EXPECT_EQ(list.games[0].owner_name, "alice");
    EXPECT_EQ(list.games[0].player_name, "alice");

    // Retomar (Load Game): se usa game_name y solo funciona porque el username ya
    // pertenece al save; el codigo de invitacion es el de la partida original.
    client->send_join_game(JoinGame{.username = username,
                                    .player_name = "alice",
                                    .appearance = {},
                                    .game_code = game_name});
    ASSERT_EQ(client->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res = client->receive_join_response();
    EXPECT_EQ(res.status, JoinStatus::SUCCESS);
    EXPECT_EQ(res.game_code, saved_invite_code);
    EXPECT_EQ(res.map_name, DEFAULT_MAP_NAME);

    ASSERT_TRUE(read_inventory(*client));
    ASSERT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server2, std::chrono::seconds(5)));

    std::filesystem::remove_all(saves_dir);
}

// La config llega de ServerApp al jugador, tanto en una partida nueva como en una
// cargada de disco: son dos caminos distintos del lobby.
TEST_F(ServerFlowTest, ConfigReachesNewAndLoadedGames) {
    const std::filesystem::path saves_dir = std::filesystem::temp_directory_path() /
                                            ("stardew_e2e_config_" + std::to_string(::getpid()));
    std::filesystem::remove_all(saves_dir);

    const GameConfig config = GameConfigParser().parse("[player]\nlife = 180\nenergy = 140\n");
    const std::string game_name = "granja-config";
    const SaveRepository saves(saves_dir.string());

    {
        const char* port = "48270";
        ServerApp server(port, TEST_MAPS_DIR, saves_dir.string(), config);
        server.start();

        auto alice = connect_client(port);
        ASSERT_TRUE(create_client(*alice, "alice", game_name, DEFAULT_MAP_NAME, true, "alice"));
        ASSERT_TRUE(force_day_end(alice.get()));
        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    const std::optional<GameSave> created = saves.load(game_name);
    ASSERT_TRUE(created.has_value());
    ASSERT_EQ(created->players.size(), 1u);
    EXPECT_EQ(created->players[0].health_max, 180u);
    EXPECT_EQ(created->players[0].energy_max, 140u);

    {
        const char* port = "48271";
        ServerApp server(port, TEST_MAPS_DIR, saves_dir.string(), config);
        server.start();

        // Alice carga la partida guardada y Bob entra nuevo: Bob nace con la
        // config que recibio la partida cargada.
        auto alice = connect_client(port);
        ASSERT_TRUE(join_client(*alice, "alice", game_name, "alice"));
        auto bob = connect_client(port);
        ASSERT_TRUE(join_client(*bob, "bob", game_name, "bob"));

        std::vector<ClientProtocol*> clients{alice.get(), bob.get()};
        ASSERT_TRUE(force_day_end(clients));
        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    const std::optional<GameSave> loaded = saves.load(game_name);
    ASSERT_TRUE(loaded.has_value());
    bool found_bob = false;
    for (const PlayerSave& player: loaded->players) {
        if (player.name != "bob") {
            continue;
        }
        found_bob = true;
        EXPECT_EQ(player.health_max, 180u);
        EXPECT_EQ(player.energy_max, 140u);
    }
    EXPECT_TRUE(found_bob);

    std::filesystem::remove_all(saves_dir);
}

TEST_F(ServerFlowTest, MultiplayerSavedGameListsAndLoadsOwnCharacter) {
    const std::filesystem::path saves_dir = std::filesystem::temp_directory_path() /
                                            ("stardew_e2e_multi_" + std::to_string(::getpid()));
    std::filesystem::remove_all(saves_dir);

    const std::string game_name = "coop-guardada";
    const PlayerAppearance bob_appearance{.hat = 3, .hair = 5, .shirt = 7, .pants = 2};
    std::string saved_invite_code;

    {
        const char* port1 = "48032";
        ServerApp server(port1, TEST_MAPS_DIR, saves_dir.string());
        server.start();

        auto client_alice = connect_client(port1);
        ASSERT_TRUE(
                create_client(*client_alice, "Alice", game_name, DEFAULT_MAP_NAME, true, "alice"));
        saved_invite_code = invite_code_for(game_name);

        auto client_bob = connect_client(port1);
        client_bob->send_join_game(JoinGame{.username = "bob",
                                            .player_name = "Bobby",
                                            .appearance = bob_appearance,
                                            .game_code = saved_invite_code});
        ASSERT_EQ(client_bob->receive_event_type(), ServerEventType::JOIN_RESPONSE);
        const JoinResponse bob_join = client_bob->receive_join_response();
        ASSERT_EQ(bob_join.status, JoinStatus::SUCCESS);
        ASSERT_TRUE(read_inventory(*client_bob));
        ASSERT_TRUE(move_and_read_snapshot(*client_bob));

        std::vector<ClientProtocol*> clients{client_alice.get(), client_bob.get()};
        ASSERT_TRUE(force_day_end(clients));

        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    {
        const char* port2 = "48033";
        ServerApp server(port2, TEST_MAPS_DIR, saves_dir.string());
        server.start();

        auto client_bob = connect_client(port2);
        client_bob->send_list_games("bob");
        ASSERT_EQ(client_bob->receive_event_type(), ServerEventType::GAME_LIST);
        const GameList list = client_bob->receive_game_list();
        ASSERT_EQ(list.games.size(), 1u);
        EXPECT_EQ(list.games[0].game_name, game_name);
        EXPECT_EQ(list.games[0].owner_name, "Alice");
        EXPECT_EQ(list.games[0].player_name, "Bobby");

        client_bob->send_join_game(JoinGame{.username = "bob",
                                            .player_name = "Alice",
                                            .appearance = {},
                                            .game_code = game_name});
        ASSERT_EQ(client_bob->receive_event_type(), ServerEventType::JOIN_RESPONSE);
        const JoinResponse load_response = client_bob->receive_join_response();
        EXPECT_EQ(load_response.status, JoinStatus::SUCCESS);
        EXPECT_EQ(load_response.game_code, saved_invite_code);
        ASSERT_TRUE(read_inventory(*client_bob));

        WorldSnapshot snapshot;
        ASSERT_TRUE(read_world_snapshot(*client_bob, snapshot));
        bool found_bob = false;
        for (const auto& player: snapshot.players) {
            if (player.player_id != load_response.assigned_player_id) {
                continue;
            }
            found_bob = true;
            EXPECT_EQ(player.appearance.hat, bob_appearance.hat);
            EXPECT_EQ(player.appearance.hair, bob_appearance.hair);
            EXPECT_EQ(player.appearance.shirt, bob_appearance.shirt);
            EXPECT_EQ(player.appearance.pants, bob_appearance.pants);
            break;
        }
        EXPECT_TRUE(found_bob);

        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    std::filesystem::remove_all(saves_dir);
}

TEST_F(ServerFlowTest, NewGameDefaultsToSingleplayerAndCanBeEnabled) {
    const char* port = "48045";
    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    const std::string username_a = "alice";
    const std::string username_b = "bob";
    const std::string game_name = "single-to-multi";

    // Client A crea la partida por defecto (CreateGame.multiplayer es false)
    CreateGame create_dto{
            .username = username_a,
            .player_name = "alice",
            .appearance = {},
            .game_name = game_name,
            .map_name = DEFAULT_MAP_NAME,
    };
    EXPECT_FALSE(create_dto.multiplayer);
    client_a->send_create_game(create_dto);
    ASSERT_EQ(client_a->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse create_res = client_a->receive_join_response();
    EXPECT_EQ(create_res.status, JoinStatus::SUCCESS);
    const std::string invite_code = create_res.game_code;
    ASSERT_TRUE(read_inventory(*client_a));

    // Client B intenta unirse por invite_code mientras es single -> GAME_NOT_FOUND
    client_b->send_join_game(JoinGame{
            .username = username_b,
            .player_name = "bob",
            .appearance = {},
            .game_code = invite_code,
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res_b = client_b->receive_join_response();
    EXPECT_EQ(res_b.status, JoinStatus::GAME_NOT_FOUND);

    // Owner habilita multiplayer
    client_a->send_enable_multiplayer();

    // Drenamos snapshots hasta recibir MULTIPLAYER_STATUS
    MultiplayerStatus status;
    while (true) {
        ServerEventType evt = client_a->receive_event_type();
        if (evt == ServerEventType::WORLD_SNAPSHOT) {
            client_a->receive_world_snapshot();
            continue;
        }
        if (evt == ServerEventType::MULTIPLAYER_STATUS) {
            status = client_a->receive_multiplayer_status();
            break;
        }
    }
    EXPECT_EQ(status.status, JoinStatus::SUCCESS);
    EXPECT_EQ(status.invite_code, invite_code);

    // Habilitar de nuevo es idempotente
    client_a->send_enable_multiplayer();
    while (true) {
        ServerEventType evt = client_a->receive_event_type();
        if (evt == ServerEventType::WORLD_SNAPSHOT) {
            client_a->receive_world_snapshot();
            continue;
        }
        if (evt == ServerEventType::MULTIPLAYER_STATUS) {
            status = client_a->receive_multiplayer_status();
            break;
        }
    }
    EXPECT_EQ(status.status, JoinStatus::SUCCESS);
    EXPECT_EQ(status.invite_code, invite_code);

    // Ahora Client B puede unirse exitosamente por invite_code
    client_b->send_join_game(JoinGame{
            .username = username_b,
            .player_name = "bob",
            .appearance = {},
            .game_code = invite_code,
    });
    ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    JoinResponse res_b_multi = client_b->receive_join_response();
    EXPECT_EQ(res_b_multi.status, JoinStatus::SUCCESS);
    ASSERT_TRUE(read_inventory(*client_b));

    // Client B (no owner) intenta habilitar multiplayer -> NOT_AUTHORIZED
    client_b->send_enable_multiplayer();
    while (true) {
        ServerEventType evt = client_b->receive_event_type();
        if (evt == ServerEventType::WORLD_SNAPSHOT) {
            client_b->receive_world_snapshot();
            continue;
        }
        if (evt == ServerEventType::MULTIPLAYER_STATUS) {
            status = client_b->receive_multiplayer_status();
            break;
        }
    }
    EXPECT_EQ(status.status, JoinStatus::NOT_AUTHORIZED);

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

TEST_F(ServerFlowTest, EnableMultiplayerPersistsAcrossServerRestart) {
    const std::filesystem::path saves_dir =
            std::filesystem::temp_directory_path() / "stardew_test_mp_persist";
    std::filesystem::remove_all(saves_dir);
    std::filesystem::create_directories(saves_dir);

    const std::string username_a = "alice";
    const std::string username_b = "bob";
    const std::string game_name = "mp-persist-game";
    std::string saved_code;

    {
        const char* port1 = "48046";
        ServerApp server(port1, TEST_MAPS_DIR, saves_dir.string());
        server.start();

        auto client_a = connect_client(port1);
        CreateGame create_dto{
                .username = username_a,
                .player_name = "alice",
                .appearance = {},
                .game_name = game_name,
                .map_name = DEFAULT_MAP_NAME,
        };
        client_a->send_create_game(create_dto);
        ASSERT_EQ(client_a->receive_event_type(), ServerEventType::JOIN_RESPONSE);
        JoinResponse create_res = client_a->receive_join_response();
        EXPECT_EQ(create_res.status, JoinStatus::SUCCESS);
        saved_code = create_res.game_code;
        ASSERT_TRUE(read_inventory(*client_a));

        // Habilita multiplayer
        client_a->send_enable_multiplayer();
        while (true) {
            ServerEventType evt = client_a->receive_event_type();
            if (evt == ServerEventType::WORLD_SNAPSHOT) {
                client_a->receive_world_snapshot();
                continue;
            }
            if (evt == ServerEventType::MULTIPLAYER_STATUS) {
                MultiplayerStatus status = client_a->receive_multiplayer_status();
                EXPECT_EQ(status.status, JoinStatus::SUCCESS);
                break;
            }
        }

        ASSERT_TRUE(move_and_read_snapshot(*client_a));
        ASSERT_TRUE(force_day_end(client_a.get()));
        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    {
        const char* port2 = "48047";
        ServerApp server2(port2, TEST_MAPS_DIR, saves_dir.string());
        server2.start();

        auto client_b = connect_client(port2);

        // Bob se une directamente por invite_code a la partida guardada
        client_b->send_join_game(JoinGame{
                .username = username_b,
                .player_name = "bob",
                .appearance = {},
                .game_code = saved_code,
        });
        ASSERT_EQ(client_b->receive_event_type(), ServerEventType::JOIN_RESPONSE);
        JoinResponse res_b = client_b->receive_join_response();
        EXPECT_EQ(res_b.status, JoinStatus::SUCCESS);
        EXPECT_EQ(res_b.game_code, saved_code);

        ASSERT_TRUE(read_inventory(*client_b));
        ASSERT_TRUE(move_and_read_snapshot(*client_b));

        ASSERT_TRUE(stop_and_join_within(server2, std::chrono::seconds(5)));
    }

    std::filesystem::remove_all(saves_dir);
}

TEST_F(ServerFlowTest, DayEndOkOutsideDayEndDoesNotSave) {
    const std::filesystem::path saves_dir =
            std::filesystem::temp_directory_path() / "stardew_day_ok_no_save";
    std::filesystem::remove_all(saves_dir);
    std::filesystem::create_directories(saves_dir);

    const std::string game_name = "sin-guardado";
    {
        const char* port = "48048";
        ServerApp server(port, TEST_MAPS_DIR, saves_dir.string());
        server.start();

        auto client = connect_client(port);
        ASSERT_TRUE(create_client(*client, "alice", game_name));
        client->send_end_day_ok();
        ASSERT_TRUE(move_and_read_snapshot(*client));
        ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
    }

    EXPECT_FALSE(std::filesystem::exists(saves_dir / (game_name + ".toml")));
    std::filesystem::remove_all(saves_dir);
}

TEST_F(ServerFlowTest, DayEndWaitsForAllConnectedPlayers) {
    const char* port = "48049";
    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);
    const std::string game_name = "fin-de-dia-votos";

    ASSERT_TRUE(create_client(*client_a, "alice", game_name, DEFAULT_MAP_NAME, true, "alice"));
    ASSERT_TRUE(join_client(*client_b, "bob", game_name, "bob"));

    std::vector<ClientProtocol*> clients{client_a.get(), client_b.get()};
    uint8_t day = 0;
    for (ClientProtocol* client: clients) {
        client->send_cheat(Cheat{.type = CheatType::SET_HEALTH, .value = 0});
    }
    for (ClientProtocol* client: clients) {
        ASSERT_TRUE(wait_for_day_ending(*client, day));
    }

    client_a->send_end_day_ok();
    for (int i = 0; i < 5; ++i) {
        WorldSnapshot snapshot;
        ASSERT_TRUE(read_next_world_snapshot(*client_a, snapshot));
        EXPECT_TRUE(snapshot.is_day_ending);
        EXPECT_EQ(snapshot.current_day, day);
    }

    client_b->send_end_day_ok();
    for (ClientProtocol* client: clients) {
        ASSERT_TRUE(wait_for_next_day(*client, day));
    }

    ASSERT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}

TEST_F(ServerFlowTest, CreateGameWithInvalidPathCharactersIsRejected) {
    const char* port = "48260";

    ServerApp server(port, TEST_MAPS_DIR);
    server.start();

    auto client = connect_client(port);

    client->send_create_game(CreateGame{.username = "user_a",
                                        .player_name = "alice",
                                        .appearance = {},
                                        .game_name = "../../hack",
                                        .map_name = DEFAULT_MAP_NAME,
                                        .multiplayer = false});
    ASSERT_EQ(client->receive_event_type(), ServerEventType::JOIN_RESPONSE);
    EXPECT_EQ(client->receive_join_response().status, JoinStatus::INVALID_NAME);

    // Puede crear luego con un nombre valido sin problemas
    EXPECT_TRUE(create_client(*client, "alice", "granja_valida"));

    EXPECT_TRUE(stop_and_join_within(server, std::chrono::seconds(5)));
}
