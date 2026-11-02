#include "matches_monitor.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <iterator>
#include <stdexcept>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "game/game_limits.h"

MatchesMonitor::MatchesMonitor(const MapRegistry& maps):
        maps(maps), lobby_queue(), mtx(), lobby_clients(), matches() {
    if (maps.find(DEFAULT_MAP_NAME) == nullptr) {
        throw std::runtime_error(
                std::string("MatchesMonitor: el registro no tiene el mapa por defecto: ") +
                DEFAULT_MAP_NAME);
    }
}

void MatchesMonitor::run() {
    while (should_keep_running()) {
        try {
            IncomingCommand command = lobby_queue.pop();

            std::vector<std::unique_ptr<ClientHandler>> dead;
            {
                std::lock_guard<std::mutex> lock(mtx);
                route_locked(command);
                dead = reap_lobby_clients_locked();
            }

            for (auto& handler: dead) {
                handler->stop();
                handler->join();
            }
        } catch (const ClosedQueue&) {
            break;
        }
    }
}

void MatchesMonitor::accept_client(Socket socket, uint32_t client_id) {
    auto handler = std::make_unique<ClientHandler>(std::move(socket), client_id, lobby_queue);

    std::lock_guard<std::mutex> lock(mtx);
    ClientHandler& stored = *lobby_clients.emplace(client_id, std::move(handler)).first->second;
    stored.start();
}

void MatchesMonitor::stop_all() {
    {
        std::lock_guard<std::mutex> lock(mtx);

        for (auto& entry: matches) {
            entry.second->stop();
        }
        for (auto& entry: lobby_clients) {
            entry.second->stop();
        }
    }

    try {
        lobby_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }

    Thread::stop();
}

void MatchesMonitor::join_all() {
    Thread::join();
    std::vector<Match*> running_matches;
    std::vector<ClientHandler*> running_lobby_clients;
    {
        std::lock_guard<std::mutex> lock(mtx);
        std::transform(matches.begin(), matches.end(), std::back_inserter(running_matches),
                       [](const auto& entry) { return entry.second.get(); });
        std::transform(lobby_clients.begin(), lobby_clients.end(),
                       std::back_inserter(running_lobby_clients),
                       [](const auto& entry) { return entry.second.get(); });
    }

    for (Match* match: running_matches) {
        match->join();
    }
    for (ClientHandler* handler: running_lobby_clients) {
        handler->join();
    }
}

void MatchesMonitor::route_locked(const IncomingCommand& command) {
    std::visit(
            [this, &command](const auto& payload) { handle_payload(command.client_id, payload); },
            command.payload);
}

void MatchesMonitor::handle_payload(uint32_t client_id, const CreateGame& payload) {
    if (lobby_clients.count(client_id) == 0) {
        return;
    }

    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (payload.game_name.empty() || payload.game_name.size() > MAX_MATCH_CODE_LENGTH ||
        matches.count(payload.game_name) != 0) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    const std::string wanted_map =
            payload.map_name.empty() ? std::string(DEFAULT_MAP_NAME) : payload.map_name;
    const Map* initial_map = maps.find(wanted_map);
    if (initial_map == nullptr) {
        send_join_response_locked(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_name, "");
        return;
    }

    Map initial_map_copy = *initial_map;
    create_match_locked(client_id, payload, std::move(initial_map_copy));
}

void MatchesMonitor::create_match_locked(uint32_t client_id, const CreateGame& payload,
                                         Map initial_map) {
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end())
        return;

    auto handler = std::move(it->second);
    lobby_clients.erase(it);

    const std::string map_id =
            payload.map_name.empty() ? std::string(DEFAULT_MAP_NAME) : payload.map_name;
    auto new_match = std::make_unique<Match>(std::move(initial_map), payload.game_name, map_id);
    Match* match = new_match.get();

    JoinStatus status = match->try_join_client(handler, payload.player_name);

    if (status == JoinStatus::SUCCESS) {
        matches.emplace(payload.game_name, std::move(new_match));
        match->enqueue(IncomingCommand{client_id, payload});
        match->start();
    } else {
        // Devuelve al cliente al lobby si no pudo unirse
        ClientHandler* raw = handler.get();
        lobby_clients.emplace(client_id, std::move(handler));
        raw->push_event(ServerMessage(JoinResponse{status, client_id, payload.game_name, ""}));
    }
}

void MatchesMonitor::handle_payload(uint32_t client_id, const JoinGame& payload) {
    auto it_client = lobby_clients.find(client_id);
    if (it_client == lobby_clients.end()) {
        return;
    }

    auto it_match = matches.find(payload.game_code);
    if (it_match == matches.end()) {
        send_join_response_locked(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_code, "");
        return;
    }

    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_code, "");
        return;
    }

    auto handler = std::move(it_client->second);
    lobby_clients.erase(it_client);

    Match& match = *it_match->second;
    JoinStatus status = match.try_join_client(handler, payload.player_name);

    if (status == JoinStatus::SUCCESS) {
        match.enqueue(IncomingCommand{client_id, payload});
    } else {
        // Si fue rechazado, vuelve al lobby
        ClientHandler* raw = handler.get();
        lobby_clients.emplace(client_id, std::move(handler));
        raw->push_event(ServerMessage(JoinResponse{status, client_id, payload.game_code, ""}));
    }
}

// PlayerLeft lo genera cada Match internamente y nunca llega por la
// lobby_queue. Se declara solo porque std::visit exige cubrir todos los tipos.
void MatchesMonitor::handle_payload(uint32_t, const MoveInput&) {}

void MatchesMonitor::handle_payload(uint32_t, const Action&) {}

void MatchesMonitor::handle_payload(uint32_t, const Cheat&) {}

void MatchesMonitor::handle_payload(uint32_t, const PlayerLeft&) {}

void MatchesMonitor::handle_payload(uint32_t, const ChatMessage&) {}

void MatchesMonitor::send_join_response_locked(uint32_t client_id, JoinStatus status,
                                               const std::string& code,
                                               const std::string& map_name) {
    auto it = lobby_clients.find(client_id);

    if (it == lobby_clients.end()) {
        return;
    }

    it->second->push_event(ServerMessage(JoinResponse{status, client_id, code, map_name}));
}

std::vector<std::unique_ptr<ClientHandler>> MatchesMonitor::reap_lobby_clients_locked() {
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
