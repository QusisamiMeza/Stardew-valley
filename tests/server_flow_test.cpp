#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <exception>
#include <future>
#include <memory>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

#include "client_protocol.h"
#include "../server/src/game/match.h"
#include "server.h"

// Tests de FLUJO cliente<->servidor un cliente que se conecta y manda
// algo, lo que pasa con stop() mientras hay clientes conectados, desconexiones
// abruptas y trafico concurrente de varios clientes.
namespace {

using namespace std::chrono_literals;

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

}  // namespace

// ============================================================
// ARRANQUE / PARADA
// ============================================================

// Apagar un servidor sin ningun cliente conectado no debe colgarse.
TEST(ServerFlowTest, StopWithoutAnyClient) {
    ServerApp server("48001");
    server.start();

    EXPECT_TRUE(stop_and_join_within(server, 5s));
}

// Apagar el servidor con un cliente conectado pero sin trafico: el Receiver
// esta bloqueado en recvall y el Sender bloqueado en pop. stop() debe
// desbloquear a ambos y join() debe retornar.
TEST(ServerFlowTest, StopWithIdleConnectedClient) {
    const char* port = "48002";

    ServerApp server(port);
    server.start();

    auto client = connect_client(port);
    // Confirmamos que quedo registrado y con ambos threads vivos.
    ASSERT_TRUE(move_and_read_snapshot(*client));

    EXPECT_TRUE(stop_and_join_within(server, 5s));
}

// Apagar el servidor mientras un cliente manda a full: carrera entre el
// push del Receiver a la input_queue y el close() de la misma. No debe
// colgarse ni romper.
TEST(ServerFlowTest, StopWhileClientIsSending) {
    const char* port = "48003";

    ServerApp server(port);
    server.start();

    auto client = connect_client(port);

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

    std::this_thread::sleep_for(100ms);

    EXPECT_TRUE(stop_and_join_within(server, 5s));

    keep_sending.store(false);
    sender.join();
}

// ============================================================
// BROADCAST A VARIOS CLIENTES
// ============================================================

// El snapshot de un comando se emite a TODOS los clientes de la partida: un
// cliente conectado (y ya registrado) recibe el estado aunque no haya sido
// el que mando el comando.
TEST(ServerFlowTest, BroadcastReachesAllClients) {
    const char* port = "48004";

    ServerApp server(port);
    server.start();

    auto client_a = connect_client(port);
    auto client_b = connect_client(port);

    // Cliente B: garantiza que quedo registrado en el match.
    ASSERT_TRUE(move_and_read_snapshot(*client_b));

    // Ahora Cliente A manda: el broadcast tiene que llegarle tambien a B.
    client_a->send_move_input(MoveInput{.dir_x = 1.0f, .dir_y = 0.0f});

    EXPECT_TRUE(read_world_snapshot(*client_a));
    EXPECT_TRUE(read_world_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, 5s));
}

// ============================================================
// DESCONEXIONES
// ============================================================

// Un cliente que se desconecta abruptamente (sin mandar nada) no debe
// tumbar al servidor: otro cliente puede conectarse y operar normalmente.
TEST(ServerFlowTest, AbruptDisconnectServerKeepsServing) {
    const char* port = "48005";

    ServerApp server(port);
    server.start();

    {
        // Se conecta y se va sin mandar nada.
        auto client_a = connect_client(port);
    }
    std::this_thread::sleep_for(50ms);

    auto client_b = connect_client(port);
    EXPECT_TRUE(move_and_read_snapshot(*client_b));

    EXPECT_TRUE(stop_and_join_within(server, 5s));
}

// Apagar despues de que el cliente ya se desconecto: el Sender quedo
// bloqueado en pop y debe liberarse al cerrar la output_queue en stop().
TEST(ServerFlowTest, StopAfterClientDisconnected) {
    const char* port = "48006";

    ServerApp server(port);
    server.start();

    auto client = connect_client(port);
    EXPECT_TRUE(move_and_read_snapshot(*client));
    client.reset();  // cierra la conexion
    std::this_thread::sleep_for(50ms);

    EXPECT_TRUE(stop_and_join_within(server, 5s));
}

// ============================================================
// TRAFICO CONCURRENTE
// ============================================================

// Varios clientes mandando movimientos en simultaneo; despues un stop()
// limpio. Cada cliente debe haber recibido al menos un snapshot.
TEST(ServerFlowTest, ManyClientsThenStop) {
    const char* port = "48007";
    constexpr int kClients = 4;

    ServerApp server(port);
    server.start();

    std::vector<std::unique_ptr<ClientProtocol>> clients;
    clients.reserve(kClients);
    for (int i = 0; i < kClients; ++i) {
        clients.push_back(connect_client(port));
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

    std::this_thread::sleep_for(150ms);

    EXPECT_TRUE(stop_and_join_within(server, 5s));

    keep_sending.store(false);
    for (auto& worker : workers) {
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
TEST(ServerFlowTest, DisconnectedClientIsReaped) {
    const char* port = "48008";

    Match match;
    match.start();

    auto [server_side, client_side] = make_socket_pair(port);
    match.add_client(std::move(server_side), 1);
    ASSERT_EQ(match.client_count(), 1u);

    client_side.close();  // el cliente se va

    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (match.client_count() != 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(10ms);
    }
    EXPECT_EQ(match.client_count(), 0u);

    match.stop();
    match.join();
}

// Un comando desconocido corta la conexion y el cliente se reapea.
TEST(ServerFlowTest, UnknownCommandDisconnectsClient) {
    const char* port = "48009";

    Match match;
    match.start();

    auto [server_side, client_side] = make_socket_pair(port);
    match.add_client(std::move(server_side), 1);
    ASSERT_EQ(match.client_count(), 1u);

    const uint8_t unknown_opcode = 0xFF;
    client_side.sendall(&unknown_opcode, sizeof(unknown_opcode));

    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (match.client_count() != 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(10ms);
    }
    EXPECT_EQ(match.client_count(), 0u);

    match.stop();
    match.join();
}
