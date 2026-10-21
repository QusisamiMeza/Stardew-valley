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
    // `map_id` es el ID de red del mapa (stem del archivo), lo que el cliente
    // necesita para saber que asset cargar.
    Match(const Map& initial_map, std::string code, std::string map_id);

    void start();
    void stop();
    void join();

    // Traslada la propiedad de un cliente a esta partida.
    void add_client(std::unique_ptr<ClientHandler> handler);

    // Comandos ya ruteados por el lobby. Lanza ClosedQueue si el match se
    // esta apagando.
    void enqueue(const IncomingCommand& command);

    // La cola de entrada del game loop, para que el monitor redirija a ella
    // el Receiver del cliente una vez aceptado el handshake.
    Queue<IncomingCommand>& get_input_queue();

    // ID de red del mapa (stem del archivo .toml).
    const std::string& get_map_name() const;

    // Consultas sincronas del monitor para pre-validar un JOIN sin sacar al
    // cliente del lobby (protegidas por clients_mtx).
    bool is_full() const;
    bool has_player_name(const std::string& name) const;

    // Entrega el estado a todos los clientes unidos al match (lo llama el
    // game loop en CADA tick).
    void broadcast(const WorldSnapshot& snapshot) override;

    // Cantidad de clientes conectados (para tests / diagnostico).
    std::size_t client_count() const;

    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

private:
    std::string game_code;
    std::string map_id;
    Queue<IncomingCommand> input_queue;
    GameLoop game_loop;

    mutable std::mutex clients_mtx;
    // Clientes por id: lookup directo para responderle al que hizo join y
    // para reapear sin escanear la lista.
    std::map<uint32_t, std::unique_ptr<ClientHandler>> clients;
    // Ids que terminaron el handshake en SUCCESS: solo a ellos se les manda
    // snapshot; los demas, aunque esten en `clients`, todavia no juegan.
    std::set<uint32_t> playing_clients;
    // Espejo de los nombres dentro del mundo, para que el monitor pueda
    // pre-validar un JOIN sin tocar el World (que es del game loop).
    std::set<std::string> joined_names;
    // id -> nombre del jugador unido, para poder limpiar joined_names al reapear.
    std::map<uint32_t, std::string> name_by_client;

    // Se llama en el game loop en cada tick, haya o no comandos.
    void on_tick() override;

    // Responde el resultado del handshake al cliente y, si fue exitoso, lo
    // marca como unido (lo llama el game loop desde apply, mismo thread que
    // el broadcast y el reaping).
    void respond_join(uint32_t client_id, JoinStatus status,
                      const std::string& player_name) override;

    // Avisa al game loop (via la queue) que un cliente se desconecto.
    void notify_player_left(uint32_t client_id);

    // Aisla y devuelve los handlers desconectados (para apagarlos FUERA del
    // lock). Requiere clients_mtx tomado.
    std::vector<std::unique_ptr<ClientHandler>> reap_dead_clients_locked();
};

#endif  // MATCH_H
