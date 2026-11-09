#ifndef LOBBY_MANAGER_H
#define LOBBY_MANAGER_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "../../common/queue.h"
#include "../../common/socket.h"
#include "../../common/thread.h"
#include "client_handler/lobby_command.h"
#include "invite_code_generator.h"
#include "persistence/save_repository.h"

#include "map_registry.h"
#include "matches_monitor.h"

// Gestiona los clientes en la sala de espera y despacha los comandos del lobby.
class LobbyManager: public Thread {
public:
    LobbyManager(const MapRegistry& maps, std::shared_ptr<SaveRepository> saves,
                 MatchesMonitor& monitor);

    // Registra un nuevo cliente entrante creando su ClientHandler apuntando a lobby_queue.
    void accept_client(Socket socket, uint32_t client_id);

    // Loop principal de consumo y despacho de comandos del lobby.
    virtual void run() override;

    // Cierra la cola del lobby y detiene el hilo.
    virtual void stop() override;

    LobbyManager(const LobbyManager&) = delete;
    LobbyManager& operator=(const LobbyManager&) = delete;

private:
    const MapRegistry& maps;
    std::shared_ptr<SaveRepository> saves;
    MatchesMonitor& monitor;
    Queue<LobbyCommand> lobby_queue;
    InviteCodeGenerator invite_codes;

    void dispatch_command(const LobbyCommand& command);

    std::string generate_invite_code();
    bool is_invite_code_taken(const std::string& invite_code) const;

    std::optional<JoinStatus> resolve_join(uint32_t client_id, const JoinGame& payload,
                                           const std::string& token_hash);
    std::optional<JoinStatus> resolve_saved_join(uint32_t client_id, const JoinGame& payload,
                                                 const std::string& token_hash);
    JoinStatus join_loaded_save(uint32_t client_id, const JoinGame& payload, GameSave loaded_save,
                                const std::string& token_hash);
    bool save_has_token(const GameSave& save, const std::string& token_hash) const;

    void handle_payload(uint32_t client_id, const CreateGame& payload);
    void handle_payload(uint32_t client_id, const JoinGame& payload);
    void handle_payload(uint32_t client_id, const ListWorlds& payload);
    void handle_payload(uint32_t client_id, const ListGames& payload);

    void handle_create_game(uint32_t client_id, const CreateGame& payload);
    void handle_join_game(uint32_t client_id, const JoinGame& payload);
    void handle_list_worlds(uint32_t client_id, const ListWorlds& payload);
    void handle_list_games(uint32_t client_id, const ListGames& payload);

    void send_join_response(uint32_t client_id, JoinStatus status, const std::string& code,
                            const std::string& map_name);
};

#endif  // LOBBY_MANAGER_H
