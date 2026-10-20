#ifndef MATCH_H
#define MATCH_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <variant>
#include <vector>

#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../client_handler/client_handler.h"
#include "../client_handler/incoming_command.h"
#include "game_loop.h"

// Una partida. Encapsula el estado compartido del match: la queue de entrada
// (unica, compartida por todos los recv de la partida), el game loop (su unico
// lector) y el registro de clientes conectados a esta partida.
//
// El game loop entrega UN WorldSnapshot por tick, que se emite a TODOS los
// clientes del match (broadcast): asi cada jugador ve el estado global.
class Match {
public:
    Match();

    void start();
    void stop();
    void join();

    // Suma un cliente a esta partida y arranca sus threads.
    void add_client(Socket socket, uint32_t client_id);

    // Entrega el estado a todos los clientes del match (lo llama el game loop).
    void broadcast(const WorldSnapshot& snapshot);

    // Cantidad de clientes conectados (para tests / diagnostico).
    std::size_t client_count() const;

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

private:
    Queue<IncomingCommand> input_queue;
    GameLoop game_loop;

    mutable std::mutex clients_mtx;
    std::vector<std::unique_ptr<ClientHandler>> clients;

    // Logica periodica del match: la llama el game loop en CADA tick, haya o
    // no comandos. Hoy solo reapea clientes desconectados.
    void on_tick();

    // Avisa al game loop (via la queue) que un jugador entro o salio.
    void notify_game_loop(uint32_t client_id, std::variant<PlayerJoined, PlayerLeft> event);

    // Reapea clientes desconectados. Precondicion: clients_mtx tomado.
    void reap_dead_clients_locked();
};

#endif // MATCH_H
