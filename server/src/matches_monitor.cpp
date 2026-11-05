#include "matches_monitor.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <exception>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "game/game_limits.h"
#include "persistence/token_hash.h"

namespace {
bool is_blank(const std::string& value) {
    return std::all_of(value.begin(), value.end(),
                       [](unsigned char c) { return std::isspace(c) != 0; });
}
}  // namespace

MatchesMonitor::MatchesMonitor(const MapRegistry& maps, std::shared_ptr<SaveRepository> saves):
        maps(maps),
        saves(saves ? std::move(saves) : std::make_shared<SaveRepository>("")),
        lobby_queue(),
        mtx(),
        lobby_clients(),
        matches() {
    if (maps.find(DEFAULT_MAP_NAME) == nullptr) {
        throw std::runtime_error(std::string("MatchesMonitor: falta el mapa por defecto: ") +
                                 DEFAULT_MAP_NAME);
    }
}

void MatchesMonitor::run() {
    while (should_keep_running()) {
        IncomingCommand command;
        try {
            command = lobby_queue.pop();
        } catch (const ClosedQueue&) {
            break;
        }

        try {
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
        } catch (const std::exception& err) {
            std::cerr << "MatchesMonitor: error procesando el comando del cliente "
                      << command.client_id << ": " << err.what() << "\n";
        } catch (...) {
            std::cerr << "MatchesMonitor: error desconocido procesando el comando del cliente "
                      << command.client_id << "\n";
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

    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (payload.game_name.empty() || payload.game_name.size() > MAX_MATCH_CODE_LENGTH ||
        is_blank(payload.game_name)) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_name, "");
        return;
    }

    if (matches.count(payload.game_name) != 0 || saves->exists(payload.game_name)) {
        send_join_response_locked(client_id, JoinStatus::GAME_ALREADY_EXISTS, payload.game_name,
                                  "");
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
    GameSave initial_save;
    initial_save.game_name = payload.game_name;
    initial_save.map_id = map_id;
    initial_save.owner_name = payload.player_name;
    initial_save.owner_appearance = payload.appearance;
    initial_save.multiplayer = payload.multiplayer;

    std::string owner_token_hash = compute_token_hash(payload.token);

    auto new_match = std::make_unique<Match>(std::move(initial_map), payload.game_name, map_id,
                                             saves, std::move(initial_save), owner_token_hash);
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

Match* MatchesMonitor::get_or_load_match_locked(const std::string& game_code) {
    auto match_it = matches.find(game_code);
    if (match_it != matches.end()) {
        return match_it->second.get();
    }

    auto loaded_save = saves->load(game_code);
    if (!loaded_save.has_value() || loaded_save->game_name != game_code) {
        return nullptr;
    }

    const Map* map = maps.find(loaded_save->map_id);
    if (map == nullptr) {
        return nullptr;
    }

    const std::string loaded_code = loaded_save->game_name;
    const std::string loaded_map_id = loaded_save->map_id;
    GameSave loaded = std::move(*loaded_save);

    auto loaded_match =
            std::make_unique<Match>(*map, loaded_code, loaded_map_id, saves, std::move(loaded));
    Match* match = loaded_match.get();
    matches.emplace(game_code, std::move(loaded_match));
    match->start();
    return match;
}

void MatchesMonitor::transfer_client_to_match_locked(uint32_t client_id, Match& match,
                                                     const JoinGame& payload) {
    auto it_client = lobby_clients.find(client_id);
    if (it_client == lobby_clients.end()) {
        return;
    }

    auto handler = std::move(it_client->second);
    lobby_clients.erase(it_client);

    JoinStatus status = match.try_join_client(handler, payload.player_name);
    if (status == JoinStatus::SUCCESS) {
        match.enqueue(IncomingCommand{client_id, payload});
        return;
    }

    ClientHandler* raw = handler.get();
    lobby_clients.emplace(client_id, std::move(handler));
    raw->push_event(ServerMessage(JoinResponse{status, client_id, payload.game_code, ""}));
}

void MatchesMonitor::handle_payload(uint32_t client_id, const JoinGame& payload) {
    if (lobby_clients.count(client_id) == 0) {
        return;
    }

    if (payload.player_name.empty() || payload.player_name.size() > MAX_PLAYER_NAME_LENGTH ||
        is_blank(payload.player_name)) {
        send_join_response_locked(client_id, JoinStatus::INVALID_NAME, payload.game_code, "");
        return;
    }

    Match* match = get_or_load_match_locked(payload.game_code);
    if (match == nullptr) {
        send_join_response_locked(client_id, JoinStatus::GAME_NOT_FOUND, payload.game_code, "");
        return;
    }

    std::string token_hash = compute_token_hash(payload.token);

    if (!match->is_multiplayer() &&
        (payload.player_name != match->owner_name() || token_hash != match->owner_token_hash())) {
        send_join_response_locked(client_id, JoinStatus::NOT_AUTHORIZED, payload.game_code, "");
        return;
    }

    const JoinStatus precheck = match->can_join(payload.player_name, token_hash);
    if (precheck != JoinStatus::SUCCESS) {
        send_join_response_locked(client_id, precheck, payload.game_code, "");
        return;
    }

    transfer_client_to_match_locked(client_id, *match, payload);
}

void MatchesMonitor::handle_payload(uint32_t client_id, const ListWorlds&) {
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        std::cerr << "MatchesMonitor: ListWorlds del cliente " << client_id
                  << " ignorado (no esta en el lobby)\n";
        return;
    }

    it->second->push_event(ServerMessage(WorldList{maps.list()}));
}

void MatchesMonitor::handle_payload(uint32_t client_id, const ListGames& payload) {
    auto it = lobby_clients.find(client_id);
    if (it == lobby_clients.end()) {
        std::cerr << "MatchesMonitor: ListGames del cliente " << client_id
                  << " ignorado (no esta en el lobby)\n";
        return;
    }

    std::string token_hash = compute_token_hash(payload.token);
    std::map<std::string, GameInfo> merged_games;

    // Partidas guardadas en disco (inactivas)
    std::vector<GameSave> saved = saves->list();
    for (const auto& s: saved) {
        if (matches.count(s.game_name) != 0) {
            continue;
        }
        bool matches_token =
                std::any_of(s.players.begin(), s.players.end(),
                            [&token_hash](const auto& p) { return p.token_hash == token_hash; });
        if (matches_token) {
            merged_games[s.game_name] =
                    GameInfo{s.game_name, s.owner_name, s.owner_appearance, s.multiplayer};
        }
    }

    // Partidas activas en memoria
    for (const auto& [code, match]: matches) {
        if (match->has_player_token(token_hash)) {
            merged_games[code] = match->get_game_info();
        }
    }

    std::vector<GameInfo> list;
    list.reserve(merged_games.size());
    for (auto& [name, info]: merged_games) {
        list.push_back(std::move(info));
    }

    it->second->push_event(ServerMessage(GameList{std::move(list)}));
}

// PlayerLeft lo genera cada Match internamente y nunca llega por la
// lobby_queue. Se declara solo porque std::visit exige cubrir todos los tipos.
void MatchesMonitor::handle_payload(uint32_t, const MoveInput&) {}

void MatchesMonitor::handle_payload(uint32_t, const Action&) {}

void MatchesMonitor::handle_payload(uint32_t, const Cheat&) {}

void MatchesMonitor::handle_payload(uint32_t, const PlayerLeft&) {}

void MatchesMonitor::handle_payload(uint32_t, const ChatMessage&) {}

void MatchesMonitor::handle_payload(uint32_t, const EndDayOk&) {}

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
