#include "matches_monitor.h"

#include <algorithm>
#include <exception>
#include <utility>

MatchesMonitor::MatchesMonitor(): mtx(), lobby_clients(), matches() {}

void MatchesMonitor::add_lobby_client(uint32_t client_id, std::unique_ptr<ClientHandler> handler) {
    std::lock_guard<std::mutex> lock(mtx);
    auto insertion_result = lobby_clients.emplace(client_id, std::move(handler));
    auto iterator = insertion_result.first;
    iterator->second->start();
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
                                                 std::unique_ptr<Match>& match_candidate) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    if (matches.count(payload.game_name) != 0) {
        return JoinStatus::GAME_ALREADY_EXISTS;
    }

    JoinStatus status = transfer_client_to_match_locked(
            client_id, *match_candidate,
            JoinGame{payload.username, payload.player_name, payload.appearance, payload.game_name});
    if (status != JoinStatus::SUCCESS) {
        return status;
    }

    Match* match_ptr = match_candidate.get();
    matches.emplace(payload.game_name, std::move(match_candidate));
    match_ptr->start();
    return JoinStatus::SUCCESS;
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
                                             std::unique_ptr<Match>& match_candidate) {
    std::lock_guard<std::mutex> lock(mtx);
    if (lobby_clients.count(client_id) == 0) {
        return JoinStatus::GAME_NOT_FOUND;
    }

    const std::string& candidate_game_name = match_candidate->get_game_name();

    // 1. ¿Ya hay una partida activa con ese nombre de partida?
    auto active_it = matches.find(candidate_game_name);
    if (active_it != matches.end()) {
        Match& active_match = *active_it->second;
        if (!active_match.is_multiplayer()) {
            return JoinStatus::GAME_NOT_FOUND;
        }
        return transfer_client_to_match_locked(client_id, active_match, payload);
    }

    Match* active_by_code = find_match_by_invite_code_locked(match_candidate->get_invite_code());
    if (active_by_code != nullptr) {
        if (!active_by_code->is_multiplayer()) {
            return JoinStatus::GAME_NOT_FOUND;
        }
        return transfer_client_to_match_locked(client_id, *active_by_code, payload);
    }

    const JoinStatus status = transfer_client_to_match_locked(client_id, *match_candidate, payload);
    if (status != JoinStatus::SUCCESS) {
        return status;
    }

    Match* match_ptr = match_candidate.get();
    matches.emplace(candidate_game_name, std::move(match_candidate));
    match_ptr->start();
    return JoinStatus::SUCCESS;
}

std::vector<GameInfo> MatchesMonitor::list_active_games(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<GameInfo> user_games;

    for (const auto& entry: matches) {
        const auto& match = entry.second;
        if (!match->has_user(username)) {
            continue;
        }

        GameInfo info = match->get_game_info();
        info.player_name = match->player_name_for_user(username);
        info.player_appearance = match->player_appearance_for_user(username);
        user_games.push_back(std::move(info));
    }

    return user_games;
}

Match* MatchesMonitor::find_match_by_invite_code_locked(const std::string& invite_code) {
    if (invite_code.empty()) {
        return nullptr;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& entry: matches) {
        // cppcheck-suppress useStlAlgorithm
        if (entry.second->get_invite_code() == invite_code) {
            return entry.second.get();
        }
    }
    return nullptr;
}

bool MatchesMonitor::has_match(const std::string& code) {
    std::lock_guard<std::mutex> lock(mtx);
    return matches.count(code) != 0;
}

bool MatchesMonitor::has_invite_code(const std::string& invite_code) {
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
