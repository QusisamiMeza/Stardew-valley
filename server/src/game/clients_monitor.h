#ifndef CLIENTS_MONITOR_H
#define CLIENTS_MONITOR_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/queue.h"
#include "../client_handler/client_handler.h"
#include "../client_handler/game_command.h"
#include "../client_handler/server_message.h"
#include "../game_config.h"
#include "../persistence/game_save.h"

// Protege el roster y la identidad de los clientes de una partida.
class ClientsMonitor {
public:
    ClientsMonitor(Queue<GameCommand>& input_queue, const GameSave& initial_save,
                   std::string owner_username, GameConfig game_config = {});

    // Valida e incorpora un cliente a la partida reservando su nombre y lugar.
    JoinStatus reserve_client(std::unique_ptr<ClientHandler>& handler, const std::string& username,
                              const std::string& player_name,
                              const PlayerAppearance& appearance = {});

    // Confirma o libera la reserva de join y responde al cliente.
    void respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                      const std::string& username, const ServerMessage& response);

    bool send(uint32_t client_id, const ServerMessage& message);

    bool deliver_to_playing(uint32_t client_id, const ServerMessage& message);

    void broadcast_to_playing(const ServerMessage& message);

    std::vector<std::unique_ptr<ClientHandler>> reap_dead(std::vector<std::string>& dead_users);
    std::vector<std::unique_ptr<ClientHandler>> reap_dead();

    std::vector<std::string> connected_users();

    void stop_all();

    void join_all();

    std::size_t client_count();

    bool is_full();

    bool has_player_name(const std::string& name);

    bool has_user(const std::string& username);

    std::string player_name_for_user(const std::string& username);

    PlayerAppearance player_appearance_for_user(const std::string& username);

    bool is_user_connected(const std::string& username);

    bool is_multiplayer();

    bool is_owner(uint32_t client_id);

    void enable_multiplayer();

    const std::string& owner_name() const;

    const std::string& owner_username() const;

    ClientsMonitor(const ClientsMonitor&) = delete;
    ClientsMonitor& operator=(const ClientsMonitor&) = delete;

private:
    struct PendingJoin {
        std::string username;
        std::string player_name;
        PlayerAppearance appearance{};
    };

    void confirm_join_locked(uint32_t client_id, const std::string& username,
                             const std::string& player_name, const PlayerAppearance& appearance);

    Queue<GameCommand>& input_queue;

    std::mutex mtx;
    std::map<uint32_t, std::unique_ptr<ClientHandler>> clients;
    std::set<uint32_t> playing_clients;
    std::set<std::string> joined_names;
    std::set<std::string> joined_users;
    std::map<uint32_t, std::string> name_by_client;
    std::map<uint32_t, std::string> user_by_client;
    std::map<std::string, std::string> saved_player_users;
    std::map<uint32_t, PendingJoin> pending_joins;

    std::size_t max_players;
    const std::string owner_name_val;
    const std::string owner_user_val;
    PlayerAppearance owner_appearance_val;
    std::map<std::string, PlayerAppearance> player_appearances;
    bool multiplayer_mode;
};

#endif  // CLIENTS_MONITOR_H
