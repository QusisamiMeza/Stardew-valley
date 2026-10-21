#ifndef MATCH_H
#define MATCH_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../client_handler/client_handler.h"
#include "../client_handler/incoming_command.h"
#include "../client_handler/server_message.h"
#include "game_loop.h"
#include "game_loop_delegate.h"

// Una partida: tiene su game loop, su queue de comandos y sus clientes.
// Un cliente recibe snapshots recién cuando su CREATE/JOIN termina en SUCCESS.
class Match : public GameLoopDelegate {
public:
    // `initial_map` es el mapa con el que arranca el mundo; `code` es el
    // codigo de partida que valida JOIN_GAME y que devuelve el JoinResponse;
    // `on_client_left` se llama cuando un cliente se desconecta y sale del
    // match (el monitor lo usa para olvidar su routing)
    Match(const Map& initial_map, std::string code, std::function<void(uint32_t)> on_client_left);

    void start();
    void stop();
    void join();

    // Traslada la propiedad de un cliente a esta partida.
    void add_client(std::unique_ptr<ClientHandler> handler);

    // Comandos ya ruteados por el lobby. Lanza ClosedQueue si el match se
    // esta apagando.
    void enqueue(const IncomingCommand& command);

    // Entrega el estado a todos los clientes unidos al match (lo llama el
    // game loop en CADA tick).
    void broadcast(const WorldSnapshot& snapshot) override;

    // Cantidad de clientes conectados (para tests / diagnostico).
    std::size_t client_count() const;

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

private:
    std::string game_code;
    Queue<IncomingCommand> input_queue;
    GameLoop game_loop;
    std::function<void(uint32_t)> on_client_left;

    mutable std::mutex clients_mtx;
    // Clientes por id: lookup directo para responderle al que hizo join y
    // para reapear sin escanear la lista.
    std::map<uint32_t, std::unique_ptr<ClientHandler>> clients;
    // Ids que terminaron el handshake en SUCCESS: solo a ellos se les manda
    // snapshot; los demas, aunque esten en `clients`, todavia no juegan.
    std::set<uint32_t> playing_clients;

    // Se llama en el game loop en cada tick, haya o no comandos.
    void on_tick() override;

    // Responde el resultado del handshake al cliente y, si fue exitoso, lo
    // marca como unido (lo llama el game loop desde apply, mismo thread que
    // el broadcast y el reaping).
    void respond_join(uint32_t client_id, JoinStatus status) override;

    // Avisa al game loop (via la queue) que un cliente se desconecto.
    void notify_player_left(uint32_t client_id);

    // Saca los clientes desconectados y devuelve sus ids. Requiere clients_mtx tomado.
    std::vector<uint32_t> reap_dead_clients_locked();
};

#endif  // MATCH_H
