#ifndef LOBBY_MANAGER_H
#define LOBBY_MANAGER_H

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../common/queue.h"
#include "../../common/socket.h"
#include "../../common/thread.h"
#include "client_handler/lobby_command.h"
#include "persistence/save_repository.h"

#include "invite_code_generator.h"
#include "map_registry.h"
#include "matches_monitor.h"
#include "users_monitor.h"

class Match;

// Gestiona los clientes en la sala de espera y despacha los comandos del lobby.
class LobbyManager: public Thread {
public:
    LobbyManager(const MapRegistry& maps, std::shared_ptr<SaveRepository> saves,
                 MatchesMonitor& monitor, UsersMonitor& users, GameConfig game_config = {});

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
    UsersMonitor& users;
    GameConfig config;
    Queue<LobbyCommand> lobby_queue;
    InviteCodeGenerator invite_codes;

    void dispatch_command(const LobbyCommand& command);

    std::string generate_invite_code();
    bool is_invite_code_taken(const std::string& invite_code) const;

    std::optional<JoinStatus> resolve_join(uint32_t client_id, const JoinGame& payload);
    std::optional<JoinStatus> resolve_saved_join(uint32_t client_id, const JoinGame& payload);
    std::unique_ptr<Match> build_new_match(const CreateGame& payload,
                                           const std::string& invite_code, const Map& map,
                                           const std::string& map_id) const;
    std::unique_ptr<Match> build_match_candidate(GameSave loaded_save, const Map& map) const;
    JoinStatus join_loaded_save(uint32_t client_id, const JoinGame& payload, GameSave loaded_save);
    bool save_has_user(const GameSave& save, const std::string& username) const;
    std::string player_name_in_save(const GameSave& save, const std::string& username) const;

    void handle_payload(uint32_t client_id, const CreateGame& payload);
    void handle_payload(uint32_t client_id, const JoinGame& payload);
    void handle_payload(uint32_t client_id, const ListWorlds& payload);
    void handle_payload(uint32_t client_id, const ListGames& payload);

    void handle_create_game(uint32_t client_id, const CreateGame& payload);
    void handle_join_game(uint32_t client_id, const JoinGame& payload);
    void handle_list_worlds(uint32_t client_id, const ListWorlds& payload);
    void handle_list_games(uint32_t client_id, const ListGames& payload);

    GameInfo build_game_info(const GameSave& save, const std::string& username) const;
    std::vector<GameInfo> merge_game_lists(const std::string& username,
                                           const std::vector<GameSave>& saved,
                                           ActiveGamesSnapshot active_snapshot) const;

    void send_join_response(uint32_t client_id, JoinStatus status, const std::string& code,
                            const std::string& map_name);
};

#endif  // LOBBY_MANAGER_H
