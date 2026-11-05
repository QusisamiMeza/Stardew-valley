#include "match.h"

#include <exception>
#include <utility>

#include "../../../common/protocol/protocol_enums.h"
#include "persistence/token_hash.h"

#include "game_limits.h"

Match::Match(Map initial_map, std::string code, std::string map_id,
             std::shared_ptr<SaveRepository> saves, GameSave initial_save,
             std::string owner_token_hash):
        game_code(std::move(code)),
        map_id(std::move(map_id)),
        game_info{game_code, initial_save.owner_name, initial_save.owner_appearance,
                  initial_save.multiplayer},
        input_queue(),
        game_loop(input_queue, std::move(initial_map), game_code, *this, std::move(saves),
                  initial_save),
        owner_name_val(initial_save.owner_name),
        owner_hash(std::move(owner_token_hash)),
        multiplayer_mode(initial_save.multiplayer),
        known_token_hashes(),
        known_player_tokens() {
    game_info.game_name = game_code;

    if (!owner_hash.empty()) {
        known_token_hashes.insert(owner_hash);
        if (!owner_name_val.empty()) {
            known_player_tokens[owner_name_val] = owner_hash;
        }
    }
    for (const auto& p: initial_save.players) {
        if (!p.token_hash.empty()) {
            known_token_hashes.insert(p.token_hash);
            if (!p.name.empty()) {
                known_player_tokens[p.name] = p.token_hash;
            }
            if (p.name == owner_name_val && owner_hash.empty()) {
                owner_hash = p.token_hash;
            }
        }
    }
}

GameInfo Match::get_game_info() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    // game_info y game_code se mantienen sincronizados desde el constructor,
    // pero se refuerza aca para que nunca se liste una partida sin nombre.
    GameInfo info = game_info;
    info.game_name = game_code;
    info.owner_name = owner_name_val;
    info.multiplayer = multiplayer_mode;
    return info;
}

bool Match::is_multiplayer() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return multiplayer_mode;
}

std::string Match::owner_name() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return owner_name_val;
}

std::string Match::owner_token_hash() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return owner_hash;
}

bool Match::has_player_token(const std::string& token_hash) const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return known_token_hashes.count(token_hash) != 0;
}

void Match::start() { game_loop.start(); }

void Match::stop() {
    game_loop.stop();
    try {
        input_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }

    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& [id, client]: clients) {
        client->stop();
    }
}

void Match::join() {
    game_loop.join();

    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& [id, client]: clients) {
        client->join();
    }
}

JoinStatus Match::can_join(const std::string& player_name, const std::string& token_hash) const {
    std::lock_guard<std::mutex> lock(clients_mtx);

    if (joined_names.count(player_name) != 0) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }

    auto saved = known_player_tokens.find(player_name);
    if (saved != known_player_tokens.end() && saved->second != token_hash) {
        return JoinStatus::NOT_AUTHORIZED;
    }

    if (playing_clients.size() >= MAX_PLAYERS_PER_MATCH) {
        return JoinStatus::GAME_FULL;
    }

    return JoinStatus::SUCCESS;
}

JoinStatus Match::try_join_client(std::unique_ptr<ClientHandler>& handler,
                                  const std::string& player_name) {
    std::lock_guard<std::mutex> lock(clients_mtx);

    if (playing_clients.size() >= MAX_PLAYERS_PER_MATCH) {
        return JoinStatus::GAME_FULL;
    }

    if (joined_names.count(player_name) != 0) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }

    const uint32_t client_id = handler->id();

    handler->set_target_queue(input_queue);

    clients.emplace(client_id, std::move(handler));

    return JoinStatus::SUCCESS;
}


void Match::enqueue(const IncomingCommand& command) { input_queue.push(command); }

Queue<IncomingCommand>& Match::get_input_queue() { return input_queue; }

const std::string& Match::get_map_name() const { return map_id; }

bool Match::is_full() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return playing_clients.size() >= MAX_PLAYERS_PER_MATCH;
}

bool Match::has_player_name(const std::string& name) const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return joined_names.count(name) != 0;
}

void Match::broadcast(const WorldSnapshot& snapshot) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    for (const auto& [id, client]: clients) {
        if (playing_clients.count(id) == 0) {
            continue;
        }
        client->push_event(snapshot);
    }
}

std::size_t Match::client_count() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return clients.size();
}

void Match::on_tick() {
    std::vector<std::unique_ptr<ClientHandler>> dead;
    {
        std::lock_guard<std::mutex> lock(clients_mtx);
        dead = reap_dead_clients_locked();
    }

    for (auto& handler: dead) {
        const uint32_t client_id = handler->id();
        handler->stop();
        handler->join();
        notify_player_left(client_id);
    }
}

void Match::send_inventory(uint32_t client_id, const Inventory& inventory) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    auto it = clients.find(client_id);

    if (it == clients.end()) {
        return;
    }

    it->second->push_event(ServerMessage(inventory));
}

void Match::respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                         const std::string& token_hash) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    auto it = clients.find(client_id);

    if (it == clients.end()) {
        return;
    }

    if (status == JoinStatus::SUCCESS) {
        playing_clients.insert(client_id);
        joined_names.insert(player_name);
        name_by_client[client_id] = player_name;
        if (!token_hash.empty()) {
            known_token_hashes.insert(token_hash);
            known_player_tokens[player_name] = token_hash;
            if (owner_hash.empty() && player_name == owner_name_val) {
                owner_hash = token_hash;
            }
        }
    }

    it->second->push_event(ServerMessage(JoinResponse{status, client_id, game_code, map_id}));
}

void Match::notify_player_left(uint32_t client_id) {
    try {
        input_queue.push(IncomingCommand{client_id, PlayerLeft{}});
    } catch (const ClosedQueue&) {
        // ...
    }
}

void Match::deliver_chat(uint32_t client_id, const ChatMessage& message) {
    std::lock_guard<std::mutex> lock(clients_mtx);

    auto it = clients.find(client_id);
    if (it == clients.end() || playing_clients.count(client_id) == 0) {
        return;
    }

    it->second->push_event(message);
}

void Match::broadcast_chat(const ChatMessage& message) {
    std::lock_guard<std::mutex> lock(clients_mtx);

    for (const auto& [id, client]: clients) {
        if (playing_clients.count(id) == 0) {
            continue;
        }
        client->push_event(message);
    }
}

std::vector<std::unique_ptr<ClientHandler>> Match::reap_dead_clients_locked() {
    std::vector<std::unique_ptr<ClientHandler>> dead;
    for (auto it = clients.begin(); it != clients.end();) {
        if (!it->second->is_disconnected()) {
            ++it;
            continue;
        }

        const uint32_t client_id = it->first;
        auto name_it = name_by_client.find(client_id);

        if (name_it != name_by_client.end()) {
            joined_names.erase(name_it->second);
            name_by_client.erase(name_it);
        }

        playing_clients.erase(client_id);
        dead.push_back(std::move(it->second));
        it = clients.erase(it);
    }
    return dead;
}
