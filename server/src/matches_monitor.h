#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "../../common/queue.h"
#include "../../common/thread.h"
#include "client_handler/client_handler.h"
#include "client_handler/incoming_command.h"
#include "game/match.h"
#include "map_registry.h"

// Nombre del mapa por defecto: CREATE_GAME con map_name vacio usa este.
constexpr const char* DEFAULT_MAP_NAME = "default";

// Limite del codigo de partida (game_name de CREATE_GAME / game_code de JOIN_GAME).
constexpr std::size_t MAX_MATCH_CODE_LENGTH = 32;

class MatchesMonitor : public Thread {
public:
    // Lanza std::runtime_error si el registry no tiene DEFAULT_MAP_NAME.
    explicit MatchesMonitor(const MapRegistry& maps);

    // Arranca el thread que consume la lobby_queue (sin partidas ni clientes).
    void start();

    // Da de alta un cliente recien conectado: su handler se agrega a
    // `lobby_clients` y arranca a leer de la lobby_queue.
    void accept_client(Socket socket, uint32_t client_id);

    // Frena el monitor, las partidas y los clientes. Despues hay que llamar a join_all().
    void stop_all();

    // Espera a que terminen todos los threads. Se llama despues de stop_all().
    void join_all();

    virtual void run() override;

    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

private:
    // Solo lectura, la posee ServerApp.
    const MapRegistry& maps;

    // Queue unica compartida por todos los Receiver de todos los clientes
    // (en el lobby y unidos). El monitor es su unico lector.
    Queue<IncomingCommand> lobby_queue;

    mutable std::mutex mtx;
    // Clientes conectados todavia sin partida.
    std::map<uint32_t, std::unique_ptr<ClientHandler>> lobby_clients;
    // Partidas existentes por codigo. Nunca se borran hasta stop_all().
    std::map<std::string, std::unique_ptr<Match>> matches;

    // Rutea un comando de la lobby_queue segun el tipo de su payload. El que llama la funcion debe tener mtx bloqueado.
    void route_locked(const IncomingCommand& command);

    // Un overload por tipo de comando. Los llama route_locked, asi que corren con mtx bloqueado.
    void handle_payload(uint32_t client_id, const CreateGame& payload);
    void handle_payload(uint32_t client_id, const JoinGame& payload);
    void handle_payload(uint32_t client_id, const MoveInput& payload);
    void handle_payload(uint32_t client_id, const PlayerLeft& payload);

    // Crea la partida y traslada el cliente a ella. El que llama la funcion debe tener mtx bloqueado.
    void create_match_locked(uint32_t client_id, const CreateGame& payload, const Map& initial_map);

    // Traslada el handler de `lobby_clients` al match y redirige su Receiver.
    // Asume que la pre-validacion ya paso. El que llama la funcion debe tener mtx bloqueado.
    void transfer_to_match_locked(uint32_t client_id, Match& match);

    // Responde un JoinResponse por un rechazo que decide el PROPIO monitor: el
    // cliente sigue en lobby_clients y puede reintentar. El que llama la
    // funcion debe tener mtx bloqueado.
    void send_join_response_locked(uint32_t client_id, JoinStatus status,  const std::string& code, const std::string& map_name);

    // Aisla y devuelve los handlers del lobby desconectados (para apagarlos
    // FUERA del lock). El que llama la funcion debe tener mtx bloqueado.
    std::vector<std::unique_ptr<ClientHandler>> reap_lobby_clients_locked();
};

#endif  // MATCHES_MONITOR_H
