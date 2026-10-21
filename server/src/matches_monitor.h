#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "../../common/queue.h"
#include "../../common/thread.h"
#include "client_handler/client_handler.h"
#include "client_handler/incoming_command.h"
#include "game/match.h"
#include "lobby_thread.h"
#include "map_registry.h"

// Nombre del mapa por defecto: CREATE_GAME con map_name vacio usa este.
constexpr const char* DEFAULT_MAP_NAME = "Valle por defecto";

// Limite del codigo de partida (game_name de CREATE_GAME / game_code de JOIN_GAME).
constexpr std::size_t MAX_MATCH_CODE_LENGTH = 32;

// Administra los clientes que estan en el lobby y las partidas, y rutea los
// comandos de cada cliente a su partida.
class MatchesMonitor : public LobbyDelegate {
public:
    // Lanza std::runtime_error si el registry no tiene DEFAULT_MAP_NAME.
    explicit MatchesMonitor(const MapRegistry& maps);

    // Arranca el thread del lobby (sin partidas ni clientes todavia).
    void start();

    // Da de alta un cliente recien conectado: su handler se agrega a
    // `lobby_clients` y arranca a leer de la lobby_queue.
    void accept_client(Socket socket, uint32_t client_id);

    // Frena el lobby, las partidas y los clientes. Despues hay que llamar a join_all().
    void stop_all();

    // Espera a que terminen todos los threads. Se llama despues de stop_all().
    void join_all();

    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

private:
    // Solo lectura, la posee ServerApp.
    const MapRegistry& maps;

    // Queue unica compartida por todos los Receiver de todos los clientes
    // (en el lobby y unidos). El lobby es su unico lector.
    Queue<IncomingCommand> lobby_queue;

    mutable std::mutex mtx;
    // Clientes conectados todavia sin partida.
    std::map<uint32_t, std::unique_ptr<ClientHandler>> lobby_clients;
    // Partidas existentes por codigo. Nunca se borran hasta stop_all().
    std::map<std::string, std::unique_ptr<Match>> matches;
    // Id del cliente -> codigo de su partida (para rutear MOVE_INPUT).
    std::map<uint32_t, std::string> match_code_by_client;

    // Declarado al final: se construye con *this, asi que los demas miembros tienen que existir antes.
    LobbyThread lobby;

    // Un tick del lobby: rutea los comandos de la lobby_queue y saca a los clientes desconectados.
    void lobby_tick() override;

    // Rutea un comando de la lobby_queue segun el tipo de su payload. El que llama la funcion debe tener mtx bloqueado.
    void route_locked(const IncomingCommand& command);

    // Un overload por tipo de comando. Los llama route_locked, asi que corren con mtx bloqueado.
    void handle_payload(uint32_t client_id, const CreateGame& payload);
    void handle_payload(uint32_t client_id, const JoinGame& payload);
    void handle_payload(uint32_t client_id, const MoveInput& payload);
    void handle_payload(uint32_t client_id, const PlayerLeft& payload);

    // Crea la partida y traslada el cliente a ella. El que llama la funcion debe tener mtx bloqueado.
    void create_match_locked(uint32_t client_id, const CreateGame& payload, const Map& initial_map);

    // Traslada el handler de `lobby_clients` al match, registra su routing y reenvia el comando. El que llama la funcion debe tener mtx bloqueado.
    // El match valida recien en su game loop: si rechaza el join, el cliente queda fuera del lobby (PENDIENTE: devolverlo al lobby).
    void transfer_to_match_locked(uint32_t client_id, Match& match, const std::string& game_code, const IncomingCommand& command);

    // Reenvia un comando al match del cliente, cuando ya esta en una partida. El que llama la funcion debe tener mtx bloqueado.
    void route_to_joined_match_locked(uint32_t client_id, const IncomingCommand& command);

    // Responde un JoinResponse por un rechazo que decide el PROPIO lobby (codigo/mapa de partida inexistente,
    // nombre de partida vacio/largo/tomado, nombre de jugador invalido): el cliente sigue en lobby_clients y puede reintentar.
    // Los rechazos del match NO pasan por aca. El que llama la funcion debe tener mtx bloqueado.
    void send_join_response_locked(uint32_t client_id, JoinStatus status, const std::string& code);

    // Olvida el routing de un cliente que se fue de su partida. Toma el mtx, no llamar con mtx bloqueado.
    void remove_client_routing(uint32_t client_id);

    // Saca a los clientes del lobby que se desconectaron. El que llama la funcion debe tener mtx bloqueado.
    void reap_lobby_clients_locked();
};

#endif  // MATCHES_MONITOR_H