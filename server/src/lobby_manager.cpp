#include "lobby_manager.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "game/game_limits.h"
#include "persistence/token_hash.h"

namespace {
bool is_blank(const std::string& value) {
    return std::all_of(value.begin(), value.end(),
                       [](unsigned char c) { return std::isspace(c) != 0; });
}
}  // namespace

LobbyManager::LobbyManager(const MapRegistry& maps, std::shared_ptr<SaveRepository> saves,
                           MatchesMonitor& monitor):
        maps(maps),
        saves(saves ? std::move(saves) : std::make_shared<SaveRepository>("")),
        monitor(monitor),
        lobby_queue() {
    if (maps.find(DEFAULT_MAP_NAME) == nullptr) {
        throw std::runtime_error(std::string("LobbyManager: falta el mapa por defecto: ") +
                                 DEFAULT_MAP_NAME);
    }
}

void LobbyManager::accept_client(Socket socket, uint32_t client_id) {
    auto handler = std::make_unique<ClientHandler>(std::move(socket), client_id, lobby_queue);
    monitor.add_lobby_client(client_id, std::move(handler));
}

void LobbyManager::run() {
    while (should_keep_running()) {
        IncomingCommand command;
        try {
            command = lobby_queue.pop();
        } catch (const ClosedQueue&) {
            break;
        }

        try {
            route_command(command);
        } catch (const std::exception& err) {
            std::cerr << "LobbyManager: error procesando el comando del cliente "
                      << command.client_id << ": " << err.what() << "\n";
        } catch (...) {
            std::cerr << "LobbyManager: error desconocido procesando el comando del cliente "
                      << command.client_id << "\n";
        }

        std::vector<std::unique_ptr<ClientHandler>> dead = monitor.reap_dead_lobby_clients();
        for (auto& handler: dead) {
            handler->stop();
            handler->join();
        }
    }
}

void LobbyManager::stop() {
    try {
        lobby_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }
    Thread::stop();
}

void LobbyManager::route_command(const IncomingCommand& command) {
    std::visit(
            [this, &command](const auto& payload) {
                using T = std::decay_t<decltype(payload)>;
                if constexpr (std::is_same_v<T, CreateGame>) {
                    handle_create_game(command.client_id, payload);
                } else if constexpr (std::is_same_v<T, JoinGame>) {
                    handle_join_game(command.client_id, payload);
                } else if constexpr (std::is_same_v<T, ListWorlds>) {
                    handle_list_worlds(command.client_id, payload);
                } else if constexpr (std::is_same_v<T, ListGames>) {
                    handle_list_games(command.client_id, payload);
                }
                // Otros comandos pertenecen a la partida y se descartan en el lobby
            },
            command.payload);
}

void LobbyManager::handle_create_game(uint32_t client_id, const CreateGame& payload) {
    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (payload.game_name.empty() || payload.game_name.size() > MAX_MATCH_CODE_LENGTH ||
        is_blank(payload.game_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (monitor.has_match(payload.game_name) || saves->exists(payload.game_name)) {
        send_join_response(client_id, JoinStatus::GAME_ALREADY_EXISTS, payload.game_name, "");
        return;
    }

    const std::string wanted_map =
            payload.map_name.empty() ? std::string(DEFAULT_MAP_NAME) : payload.map_name;
    const Map* initial_map = maps.find(wanted_map);
    if (initial_map == nullptr) {
        send_join_response(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_name, "");
        return;
    }

    JoinStatus status = monitor.create_and_join(client_id, payload, *initial_map, wanted_map);
    if (status != JoinStatus::SUCCESS) {
        send_join_response(client_id, status, payload.game_name, "");
    }
}

void LobbyManager::handle_join_game(uint32_t client_id, const JoinGame& payload) {
    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_code, "");
        return;
    }

    std::string token_hash = compute_token_hash(payload.token);

    auto status = monitor.join_active(client_id, payload, token_hash);
    if (!status.has_value()) {
        return;
    }

    if (*status == JoinStatus::GAME_NOT_FOUND) {
        auto loaded_save = saves->load(payload.game_code);
        if (!loaded_save.has_value() || loaded_save->game_name != payload.game_code) {
            send_join_response(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_code, "");
            return;
        }

        const Map* map = maps.find(loaded_save->map_id);
        if (map == nullptr) {
            send_join_response(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_code, "");
            return;
        }

        status = monitor.join_loaded(client_id, payload, std::move(*loaded_save), *map, token_hash);
    }

    if (*status != JoinStatus::SUCCESS) {
        send_join_response(client_id, *status, payload.game_code, "");
    }
}

void LobbyManager::handle_list_worlds(uint32_t client_id, const ListWorlds&) {
    monitor.send_to_lobby_client(client_id, ServerMessage(WorldList{maps.list()}));
}

void LobbyManager::handle_list_games(uint32_t client_id, const ListGames& payload) {
    std::vector<GameSave> saved = saves->list();
    std::string token_hash = compute_token_hash(payload.token);
    std::vector<GameInfo> games = monitor.list(token_hash, saved);
    monitor.send_to_lobby_client(client_id, ServerMessage(GameList{std::move(games)}));
}

void LobbyManager::send_join_response(uint32_t client_id, JoinStatus status,
                                      const std::string& code, const std::string& map_name) {
    monitor.send_to_lobby_client(client_id,
                                 ServerMessage(JoinResponse{status, client_id, code, map_name}));
}
