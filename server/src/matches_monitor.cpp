#include "matches_monitor.h"

#include <algorithm>
#include <exception>
#include <utility>

MatchesMonitor::MatchesMonitor(std::shared_ptr<SaveRepository> saves, GameConfig game_config):
        saves(saves ? std::move(saves) : std::make_shared<SaveRepository>("")),
        config(std::move(game_config)),
        mtx(),
        lobby_clients(),
        matches() {}

void MatchesMonitor::add_lobby_client(uint32_t client_id, std::unique_ptr<ClientHandler> handler) {
    std::lock_guard<std::mutex> lock(mtx);
    ClientHandler& stored = *lobby_clients.emplace(client_id, std::move(handler)).first->second;
    stored.start();
}

bool MatchesMonitor::send_to_lobby_client(uint32_t client_id, const ServerMessage& message) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        return false;
    }
    it->second->push_event(message);
    return true;
}

std::vector<std::unique_ptr<ClientHandler>> MatchesMonitor::reap_dead_lobby_clients() {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<std::unique_ptr<ClientHandler>> dead;

    for (auto it = lobby_clients.begin(); it != lobby_clients.end();) {
        if (!it->second->is_disconnected()) {
            ++it;
            continue;
        }

        dead.push_back(std::move(it->second));
        it = lobby_clients.erase(it);
    }

    return dead;
}

JoinStatus MatchesMonitor::create_match_and_join(uint32_t client_id, const CreateGame& payload,
                                                 const std::string& invite_code, Map initial_map,
                                                 const std::string& map_id) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    if (matches.count(payload.game_name) != 0) {
        return JoinStatus::GAME_ALREADY_EXISTS;
    }

    auto handler = std::move(it->second);
    lobby_clients.erase(it);

    GameSave initial_save;
    initial_save.game_name = payload.game_name;
    initial_save.invite_code = invite_code;
    initial_save.map_id = map_id;
    initial_save.owner_username = payload.username;
    initial_save.owner_name = payload.player_name;
    initial_save.owner_appearance = payload.appearance;
    initial_save.multiplayer = payload.multiplayer;

    auto new_match =
            std::make_unique<Match>(std::move(initial_map), payload.game_name, invite_code, map_id,
                                    saves, std::move(initial_save), payload.username, config);
    Match* match = new_match.get();

    JoinStatus status = match->reserve_client(handler, payload.username, payload.player_name,
                                              payload.appearance);

    if (status == JoinStatus::SUCCESS) {
        matches.emplace(payload.game_name, std::move(new_match));
        match->enqueue(GameCommand{
                client_id,
                PlayerJoinRequest{payload.username, payload.player_name, payload.appearance}});
        match->start();
        return JoinStatus::SUCCESS;
    }

    // Devuelve al cliente al lobby si no pudo unirse
    lobby_clients.emplace(client_id, std::move(handler));
    return status;
}

JoinStatus MatchesMonitor::transfer_client_to_match_locked(uint32_t client_id, Match& match,
                                                           const JoinGame& payload) {
    auto it_client = lobby_clients.find(client_id);
    if (it_client == lobby_clients.end()) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    auto handler = std::move(it_client->second);
    lobby_clients.erase(it_client);

    JoinStatus status = match.reserve_client(handler, payload.username, payload.player_name,
                                             payload.appearance);
    if (status == JoinStatus::SUCCESS) {
        match.enqueue(GameCommand{
                client_id,
                PlayerJoinRequest{payload.username, payload.player_name, payload.appearance}});
        return JoinStatus::SUCCESS;
    }

    lobby_clients.emplace(client_id, std::move(handler));
    return status;
}

std::optional<JoinStatus> MatchesMonitor::join_active_match(uint32_t client_id,
                                                            const JoinGame& payload) {
    std::lock_guard<std::mutex> lock(mtx);
    if (lobby_clients.count(client_id) == 0) {
        return std::nullopt;
    }

    Match* match = find_match_by_invite_code_locked(payload.game_code);
    if (match == nullptr) {
        return JoinStatus::GAME_NOT_FOUND;
    }
    if (!match->is_multiplayer()) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    return transfer_client_to_match_locked(client_id, *match, payload);
}

std::optional<JoinStatus> MatchesMonitor::resume_active_match_by_name(uint32_t client_id,
                                                                      const JoinGame& payload) {
    std::lock_guard<std::mutex> lock(mtx);
    if (lobby_clients.count(client_id) == 0) {
        return std::nullopt;
    }

    auto match_it = matches.find(payload.game_code);
    if (match_it == matches.end()) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    Match& match = *match_it->second;
    if (!match.has_user(payload.username)) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    JoinGame resolved = payload;
    const std::string saved_name = match.player_name_for_user(payload.username);
    if (!saved_name.empty()) {
        resolved.player_name = saved_name;
    }

    return transfer_client_to_match_locked(client_id, match, resolved);
}

JoinStatus MatchesMonitor::join_loaded_match(uint32_t client_id, const JoinGame& payload,
                                             GameSave loaded_save, const Map& map) {
    std::lock_guard<std::mutex> lock(mtx);
    if (lobby_clients.count(client_id) == 0) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    Match* active_match = find_match_by_invite_code_locked(payload.game_code);
    if (active_match != nullptr && !active_match->is_multiplayer()) {
        return JoinStatus::GAME_NOT_FOUND;
    }
    if (active_match != nullptr) {
        return transfer_client_to_match_locked(client_id, *active_match, payload);
    }

    const std::string loaded_code = loaded_save.game_name;
    const std::string loaded_invite_code = loaded_save.invite_code;
    const std::string loaded_map_id = loaded_save.map_id;
    const std::string loaded_owner = loaded_save.owner_username;
    auto loaded_match =
            std::make_unique<Match>(map, loaded_code, loaded_invite_code, loaded_map_id, saves,
                                    std::move(loaded_save), loaded_owner, config);
    Match& match = *loaded_match;

    const JoinStatus status = transfer_client_to_match_locked(client_id, match, payload);
    if (status != JoinStatus::SUCCESS) {
        return status;
    }

    matches.emplace(loaded_code, std::move(loaded_match));
    match.start();
    return JoinStatus::SUCCESS;
}

std::vector<GameInfo> MatchesMonitor::list(const std::string& username,
                                           const std::vector<GameSave>& saved) const {
    std::lock_guard<std::mutex> lock(mtx);
    std::map<std::string, GameInfo> merged_games;

    for (const auto& save: saved) {
        if (matches.count(save.game_name) != 0) {
            continue;
        }
        if (!save_has_user(save, username)) {
            continue;
        }
        merged_games[save.game_name] = build_game_info(save, username);
    }

    for (const auto& [code, match]: matches) {
        if (!match->has_user(username)) {
            continue;
        }
        GameInfo info = match->get_game_info();
        info.player_name = match->player_name_for_user(username);
        info.player_appearance = match->player_appearance_for_user(username);
        merged_games[code] = std::move(info);
    }

    std::vector<GameInfo> result;
    result.reserve(merged_games.size());
    for (auto& [name, info]: merged_games) {
        result.push_back(std::move(info));
    }

    return result;
}

bool MatchesMonitor::save_has_user(const GameSave& save, const std::string& username) const {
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

std::string MatchesMonitor::save_player_name(const GameSave& save,
                                             const std::string& username) const {
    if (username.empty()) {
        return "";
    }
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

PlayerAppearance MatchesMonitor::save_player_appearance(const GameSave& save,
                                                        const std::string& username) const {
    if (username.empty()) {
        return PlayerAppearance{};
    }
    for (const auto& player: save.players) {
        // cppcheck-suppress useStlAlgorithm
        if (player.username == username) {
            return player.appearance;
        }
    }
    if (!save.owner_username.empty() && save.owner_username == username) {
        return save.owner_appearance;
    }
    return PlayerAppearance{};
}

GameInfo MatchesMonitor::build_game_info(const GameSave& save, const std::string& username) const {
    GameInfo info;
    info.game_name = save.game_name;
    info.owner_name = save.owner_name;
    info.owner_appearance = save.owner_appearance;
    info.multiplayer = save.multiplayer;
    info.player_name = save_player_name(save, username);
    info.player_appearance = save_player_appearance(save, username);
    return info;
}

bool MatchesMonitor::is_user_online(const std::string& username) const {
    if (username.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock(mtx);
    for (const auto& [code, match]: matches) {
        (void)code;
        if (match->is_user_connected(username)) {
            return true;
        }
    }
    return false;
}

Match* MatchesMonitor::find_match_by_invite_code_locked(const std::string& invite_code) const {
    if (invite_code.empty()) {
        return nullptr;
    }

    auto it = std::find_if(matches.begin(), matches.end(), [&invite_code](const auto& entry) {
        return entry.second->get_invite_code() == invite_code;
    });
    return it == matches.end() ? nullptr : it->second.get();
}

bool MatchesMonitor::has_match(const std::string& code) const {
    std::lock_guard<std::mutex> lock(mtx);
    return matches.count(code) != 0;
}

bool MatchesMonitor::has_invite_code(const std::string& invite_code) const {
    std::lock_guard<std::mutex> lock(mtx);
    return find_match_by_invite_code_locked(invite_code) != nullptr;
}

void MatchesMonitor::stop_all() {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& entry: matches) {
        entry.second->stop();
    }
    for (auto& entry: lobby_clients) {
        entry.second->stop();
    }
}

void MatchesMonitor::join_all() {
    std::vector<Match*> running_matches;
    std::vector<ClientHandler*> running_lobby_clients;
    {
        std::lock_guard<std::mutex> lock(mtx);
        for (const auto& entry: matches) {
            // cppcheck-suppress useStlAlgorithm
            running_matches.push_back(entry.second.get());
        }
        for (const auto& entry: lobby_clients) {
            // cppcheck-suppress useStlAlgorithm
            running_lobby_clients.push_back(entry.second.get());
        }
    }

    for (Match* match: running_matches) {
        match->join();
    }
    for (ClientHandler* handler: running_lobby_clients) {
        handler->join();
    }
}
