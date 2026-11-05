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

// Nombre del mapa por defecto.
constexpr const char* DEFAULT_MAP_NAME = "default";

// Longitud máxima del código de partida.
constexpr std::size_t MAX_MATCH_CODE_LENGTH = 32;

// Monitor central encardo de gestionar partidas activas y clientes en la sala de espera.
class MatchesMonitor: public Thread {
public:
    // Inicializa el monitor con el registro de mapas. Lanza std::runtime_error si falta el mapa por
    // defecto.
    explicit MatchesMonitor(const MapRegistry& maps,
                            std::shared_ptr<SaveRepository> saves = nullptr);

    // Registra un nuevo cliente en la sala de espera.
    void accept_client(Socket socket, uint32_t client_id);

    // Detiene el monitor, todas las partidas y clientes conectados.
    void stop_all();

    // Espera la finalización de todos los hilos activos.
    void join_all();

    // Bucle principal de la redireccion de comandos.
    virtual void run() override;

    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

private:
    const MapRegistry& maps;
    Queue<IncomingCommand> lobby_queue;
    std::shared_ptr<SaveRepository> saves;

    mutable std::mutex mtx;
    std::map<uint32_t, std::unique_ptr<ClientHandler>> lobby_clients;
    std::map<std::string, std::unique_ptr<Match>> matches;

    // Rutea un comando de la queue según su tipo (requiere mtx tomado).
    void route_locked(const IncomingCommand& command);

    // Procesa la orden de creación de partida (requiere mtx tomado).
    void handle_payload(uint32_t client_id, const CreateGame& payload);

    // Procesa la orden de unión a una partida (requiere mtx tomado).
    void handle_payload(uint32_t client_id, const JoinGame& payload);

    // Procesa la orden de movimiento de un cliente (requiere mtx tomado).
    void handle_payload(uint32_t client_id, const MoveInput& payload);

    // Un cliente en el lobby todavia no tiene jugador: se descarta.
    void handle_payload(uint32_t client_id, const Action& payload);

    // Un cliente en el lobby todavia no tiene jugador: se descarta.
    void handle_payload(uint32_t client_id, const Cheat& payload);

    // Procesa la desconexión de un cliente (requiere mtx tomado).
    void handle_payload(uint32_t client_id, const PlayerLeft& payload);

    void handle_payload(uint32_t client_id, const ChatMessage& payload);

    void handle_payload(uint32_t client_id, const ListWorlds& payload);

    void handle_payload(uint32_t client_id, const ListGames& payload);

    void handle_payload(uint32_t client_id, const EndDayOk& payload);

    // Crea una partida y transfiere al cliente iniciador (requiere mtx tomado).
    void create_match_locked(uint32_t client_id, const CreateGame& payload, Map initial_map);

    // Obtiene una partida activa o la carga desde el almacenamiento (requiere mtx tomado).
    Match* get_or_load_match_locked(const std::string& game_code);

    // Transfiere el handler del lobby al match (requiere mtx tomado).
    void transfer_client_to_match_locked(uint32_t client_id, Match& match, const JoinGame& payload);

    // Envía la respuesta del intento de unión al cliente (requiere mtx tomado).
    void send_join_response_locked(uint32_t client_id, JoinStatus status, const std::string& code,
                                   const std::string& map_name);

    // Remueve y retorna los clientes desconectados de la sala de espera (requiere mtx tomado).
    std::vector<std::unique_ptr<ClientHandler>> reap_lobby_clients_locked();
};

#endif  // MATCHES_MONITOR_H
