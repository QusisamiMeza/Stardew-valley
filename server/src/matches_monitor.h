#ifndef MATCHES_MONITOR_H
#define MATCHES_MONITOR_H

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "client_handler/client_handler.h"
#include "client_handler/game_command.h"
#include "client_handler/lobby_command.h"
#include "client_handler/server_message.h"
#include "game/match.h"
#include "persistence/save_repository.h"

#include "game_config.h"

class MatchesMonitor {
public:
    explicit MatchesMonitor(std::shared_ptr<SaveRepository> saves = nullptr,
                            GameConfig game_config = {});

    // Registra un nuevo cliente en la sala de espera y arranca sus hilos de red.
    void add_lobby_client(uint32_t client_id, std::unique_ptr<ClientHandler> handler);

    // Envía un mensaje saliente a un cliente en el lobby (si sigue conectado en el lobby).
    bool send_to_lobby_client(uint32_t client_id, const ServerMessage& message);

    // Remueve y retorna los clientes desconectados de la sala de espera.
    std::vector<std::unique_ptr<ClientHandler>> reap_dead_lobby_clients();

    // Crea una partida e intenta unir al cliente iniciador
    JoinStatus create_match_and_join(uint32_t client_id, const CreateGame& payload,
                                     const std::string& invite_code, Map initial_map,
                                     const std::string& map_id);

    // Une al cliente a una partida actualmente activa en memoria
    // Devuelve nullopt si el cliente ya no está en el lobby.
    std::optional<JoinStatus> join_active_match(uint32_t client_id, const JoinGame& payload);

    // Retoma una partida activa por nombre solo si el usuario ya pertenece a ella.
    std::optional<JoinStatus> resume_active_match_by_name(uint32_t client_id,
                                                          const JoinGame& payload);

    // Crea e inicia una partida desde un GameSave previamente cargado de disco y une al cliente
    JoinStatus join_loaded_match(uint32_t client_id, const JoinGame& payload, GameSave loaded_save,
                                 const Map& map);

    // Combina partidas activas en memoria con las guardadas en disco que le fueron pasadas,
    // filtrando según pertenencia al username.
    std::vector<GameInfo> list(const std::string& username,
                               const std::vector<GameSave>& saved) const;

    bool is_user_online(const std::string& username) const;

    // Retorna true si hay una partida activa en memoria con dicho código.
    bool has_match(const std::string& code) const;

    // Retorna true si hay una partida activa con ese código de invitación.
    bool has_invite_code(const std::string& invite_code) const;

    // Detiene todas las partidas y clientes conectados.
    void stop_all();

    // Espera la finalización de todos los hilos de partidas y clientes.
    void join_all();

    MatchesMonitor(const MatchesMonitor&) = delete;
    MatchesMonitor& operator=(const MatchesMonitor&) = delete;

private:
    std::shared_ptr<SaveRepository> saves;
    GameConfig config;

    mutable std::mutex mtx;
    std::map<uint32_t, std::unique_ptr<ClientHandler>> lobby_clients;
    std::map<std::string, std::unique_ptr<Match>> matches;

    Match* find_match_by_invite_code_locked(const std::string& invite_code) const;

    bool save_has_user(const GameSave& save, const std::string& username) const;
    std::string save_player_name(const GameSave& save, const std::string& username) const;
    PlayerAppearance save_player_appearance(const GameSave& save,
                                            const std::string& username) const;
    GameInfo build_game_info(const GameSave& save, const std::string& username) const;

    JoinStatus transfer_client_to_match_locked(uint32_t client_id, Match& match,
                                               const JoinGame& payload);
};

#endif  // MATCHES_MONITOR_H
