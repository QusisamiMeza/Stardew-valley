#include "lobby_manager.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iostream>
#include <map>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "game/game_limits.h"
#include "game/match.h"

namespace {
bool is_blank(const std::string& value) {
    return std::all_of(value.begin(), value.end(),
                       [](unsigned char c) { return std::isspace(c) != 0; });
}

bool has_invalid_name_chars(const std::string& name) {
    return name.find('/') != std::string::npos || name.find('\\') != std::string::npos ||
           name.find("..") != std::string::npos;
}
}  // namespace

LobbyManager::LobbyManager(const MapRegistry& maps, std::shared_ptr<SaveRepository> saves,
                           MatchesMonitor& monitor, UsersMonitor& users, GameConfig game_config):
        maps(maps),
        saves(saves ? std::move(saves) : std::make_shared<SaveRepository>("")),
        monitor(monitor),
        users(users),
        config(std::move(game_config)),
        lobby_queue(),
        invite_codes() {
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
        LobbyCommand command;
        try {
            command = lobby_queue.pop();
        } catch (const ClosedQueue&) {
            break;
        }

        try {
            dispatch_command(command);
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

void LobbyManager::dispatch_command(const LobbyCommand& command) {
    std::visit(
            [this, &command](const auto& payload) { handle_payload(command.client_id, payload); },
            command.payload);
}

void LobbyManager::handle_payload(uint32_t client_id, const CreateGame& payload) {
    handle_create_game(client_id, payload);
}

void LobbyManager::handle_payload(uint32_t client_id, const JoinGame& payload) {
    handle_join_game(client_id, payload);
}

void LobbyManager::handle_payload(uint32_t client_id, const ListWorlds& payload) {
    handle_list_worlds(client_id, payload);
}

void LobbyManager::handle_payload(uint32_t client_id, const ListGames& payload) {
    handle_list_games(client_id, payload);
}

void LobbyManager::handle_create_game(uint32_t client_id, const CreateGame& payload) {
    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (payload.game_name.empty() || payload.game_name.size() > MAX_MATCH_CODE_LENGTH ||
        is_blank(payload.game_name) || has_invalid_name_chars(payload.game_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (!users.login(payload.username)) {
        send_join_response(client_id, JoinStatus::USER_ALREADY_CONNECTED, payload.game_name, "");
        return;
    }

    if (monitor.has_match(payload.game_name) || saves->exists(payload.game_name)) {
        users.logout(payload.username);
        send_join_response(client_id, JoinStatus::GAME_ALREADY_EXISTS, payload.game_name, "");
        return;
    }

    const std::string wanted_map =
            payload.map_name.empty() ? std::string(DEFAULT_MAP_NAME) : payload.map_name;
    const Map* initial_map = maps.find(wanted_map);
    if (initial_map == nullptr) {
        users.logout(payload.username);
        send_join_response(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_name, "");
        return;
    }

    std::unique_ptr<Match> candidate =
            build_new_match(payload, generate_invite_code(), *initial_map, wanted_map);
    JoinStatus status = monitor.create_match_and_join(client_id, payload, candidate);
    if (status != JoinStatus::SUCCESS) {
        users.logout(payload.username);
        send_join_response(client_id, status, payload.game_name, "");
    }
}

void LobbyManager::handle_join_game(uint32_t client_id, const JoinGame& payload) {
    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response(client_id, JoinStatus::INVALID_NAME, payload.game_code, "");
        return;
    }

    if (!users.login(payload.username)) {
        send_join_response(client_id, JoinStatus::USER_ALREADY_CONNECTED, payload.game_code, "");
        return;
    }

    const std::optional<JoinStatus> status = resolve_join(client_id, payload);
    if (!status.has_value() || *status != JoinStatus::SUCCESS) {
        users.logout(payload.username);
        if (status.has_value()) {
            send_join_response(client_id, *status, payload.game_code, "");
        }
    }
}

std::optional<JoinStatus> LobbyManager::resolve_join(uint32_t client_id, const JoinGame& payload) {
    std::optional<JoinStatus> status = monitor.join_active_match(client_id, payload);
    if (!status.has_value() || *status != JoinStatus::GAME_NOT_FOUND) {
        return status;
    }

    status = monitor.resume_active_match_by_name(client_id, payload);
    if (!status.has_value() || *status != JoinStatus::GAME_NOT_FOUND) {
        return status;
    }
    if (monitor.has_match(payload.game_code)) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    return resolve_saved_join(client_id, payload);
}

std::optional<JoinStatus> LobbyManager::resolve_saved_join(uint32_t client_id,
                                                           const JoinGame& payload) {
    std::optional<GameSave> loaded_save = saves->find_by_invite_code(payload.game_code);
    if (loaded_save.has_value() && !loaded_save->multiplayer) {
        return JoinStatus::GAME_NOT_FOUND;
    }
    if (loaded_save.has_value()) {
        return join_loaded_save(client_id, payload, std::move(*loaded_save));
    }

    loaded_save = saves->load(payload.game_code);
    if (!loaded_save.has_value() || !save_has_user(*loaded_save, payload.username)) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    if (loaded_save->invite_code.empty()) {
        loaded_save->invite_code = generate_invite_code();
    }

    JoinGame resolved = payload;
    const std::string saved_name = player_name_in_save(*loaded_save, payload.username);
    if (!saved_name.empty()) {
        resolved.player_name = saved_name;
    }

    return join_loaded_save(client_id, resolved, std::move(*loaded_save));
}

JoinStatus LobbyManager::join_loaded_save(uint32_t client_id, const JoinGame& payload,
                                          GameSave loaded_save) {
    const Map* map = maps.find(loaded_save.map_id);
    if (map == nullptr) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    std::unique_ptr<Match> candidate = build_match_candidate(std::move(loaded_save), *map);
    return monitor.join_loaded_match(client_id, payload, candidate);
}

std::unique_ptr<Match> LobbyManager::build_new_match(const CreateGame& payload,
                                                     const std::string& invite_code, const Map& map,
                                                     const std::string& map_id) const {
    GameSave initial_save;
    initial_save.game_name = payload.game_name;
    initial_save.invite_code = invite_code;
    initial_save.map_id = map_id;
    initial_save.owner_username = payload.username;
    initial_save.owner_name = payload.player_name;
    initial_save.owner_appearance = payload.appearance;
    initial_save.multiplayer = payload.multiplayer;

    return std::make_unique<Match>(map, payload.game_name, invite_code, map_id, saves,
                                   std::move(initial_save), payload.username, config,
                                   const_cast<UsersMonitor*>(&users));
}

std::unique_ptr<Match> LobbyManager::build_match_candidate(GameSave loaded_save,
                                                           const Map& map) const {
    const std::string game_name = loaded_save.game_name;
    const std::string invite_code = loaded_save.invite_code;
    const std::string map_id = loaded_save.map_id;
    const std::string owner_username = loaded_save.owner_username;
    return std::make_unique<Match>(map, game_name, invite_code, map_id, saves,
                                   std::move(loaded_save), owner_username, config,
                                   const_cast<UsersMonitor*>(&users));
}

bool LobbyManager::save_has_user(const GameSave& save, const std::string& username) const {
    if (username.empty()) {
        return false;
    }

    if (!save.owner_username.empty() && save.owner_username == username) {
        return true;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& player: save.players) {
        if (player.username == username) {
            return true;
        }
    }
    return false;
}

std::string LobbyManager::player_name_in_save(const GameSave& save,
                                              const std::string& username) const {
    if (username.empty()) {
        return "";
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& player: save.players) {
        // cppcheck-suppress useStlAlgorithm
        if (player.username == username) {
            return player.name;
        }
    }

    if (!save.owner_username.empty() && save.owner_username == username) {
        return save.owner_name;
    }
    return "";
}

std::string LobbyManager::generate_invite_code() {
    std::string code = invite_codes.generate();
    while (is_invite_code_taken(code)) {
        code = invite_codes.generate();
    }
    return code;
}

bool LobbyManager::is_invite_code_taken(const std::string& invite_code) const {
    return monitor.has_match(invite_code) || monitor.has_invite_code(invite_code) ||
           saves->exists(invite_code) || saves->has_invite_code(invite_code);
}

void LobbyManager::handle_list_worlds(uint32_t client_id, const ListWorlds&) {
    monitor.send_to_lobby_client(client_id, ServerMessage(WorldList{maps.list()}));
}

void LobbyManager::handle_list_games(uint32_t client_id, const ListGames& payload) {
    std::vector<GameSave> saved = saves->list();
    ActiveGamesSnapshot active_snapshot = monitor.list_active_games(payload.username);
    std::vector<GameInfo> games =
            merge_game_lists(payload.username, saved, std::move(active_snapshot));
    monitor.send_to_lobby_client(client_id, ServerMessage(GameList{std::move(games)}));
}

GameInfo LobbyManager::build_game_info(const GameSave& save, const std::string& username) const {
    GameInfo info;
    info.game_name = save.game_name;
    info.owner_name = save.owner_name;
    info.owner_appearance = save.owner_appearance;
    info.multiplayer = save.multiplayer;
    info.player_name = save.player_name_for(username);
    return info;
}

std::vector<GameInfo> LobbyManager::merge_game_lists(const std::string& username,
                                                     const std::vector<GameSave>& saved,
                                                     ActiveGamesSnapshot active_snapshot) const {
    std::map<std::string, GameInfo> merged_games;

    for (const auto& save: saved) {
        if (active_snapshot.active_game_names.count(save.game_name) != 0) {
            continue;
        }
        if (!save.has_user(username)) {
            continue;
        }
        merged_games[save.game_name] = build_game_info(save, username);
    }

    for (auto& game_info: active_snapshot.user_games) {
        merged_games[game_info.game_name] = std::move(game_info);
    }

    std::vector<GameInfo> result;
    result.reserve(merged_games.size());
    // cppcheck-suppress useStlAlgorithm
    for (auto& entry: merged_games) {
        // cppcheck-suppress useStlAlgorithm
        result.push_back(std::move(entry.second));
    }
    return result;
}

void LobbyManager::send_join_response(uint32_t client_id, JoinStatus status,
                                      const std::string& code, const std::string& map_name) {
    monitor.send_to_lobby_client(client_id,
                                 ServerMessage(JoinResponse{status, client_id, code, map_name}));
}
