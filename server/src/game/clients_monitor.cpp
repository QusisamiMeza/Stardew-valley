#include "clients_monitor.h"

#include <utility>

ClientsMonitor::ClientsMonitor(Queue<GameCommand>& input_queue, const GameSave& initial_save,
                               std::string owner_username, GameConfig game_config):
        input_queue(input_queue),
        max_players(game_config.session.max_players),
        owner_name_val(initial_save.owner_name),
        owner_user_val(!owner_username.empty() ? std::move(owner_username) :
                                                 initial_save.owner_username),
        owner_appearance_val(initial_save.owner_appearance),
        multiplayer_mode(initial_save.multiplayer) {
    for (const auto& player: initial_save.players) {
        if (!player.name.empty() && !player.username.empty()) {
            saved_player_users[player.name] = player.username;
            player_appearances[player.username] = player.appearance;
        }
    }

    if (!owner_name_val.empty() && !owner_user_val.empty()) {
        saved_player_users.emplace(owner_name_val, owner_user_val);
        player_appearances.emplace(owner_user_val, owner_appearance_val);
    }
}

JoinStatus ClientsMonitor::reserve_client(std::unique_ptr<ClientHandler>& handler,
                                          const std::string& username,
                                          const std::string& player_name,
                                          const PlayerAppearance& appearance) {
    std::lock_guard<std::mutex> lock(mtx);

    if (!multiplayer_mode && !owner_user_val.empty() && username != owner_user_val) {
        return JoinStatus::NOT_AUTHORIZED;
    }

    if (joined_names.count(player_name) != 0) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }

    if (!username.empty() && joined_users.count(username) != 0) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& entry: pending_joins) {
        if (entry.second.player_name == player_name) {
            return JoinStatus::PLAYER_NAME_TAKEN;
        }
        if (!username.empty() && entry.second.username == username) {
            return JoinStatus::PLAYER_NAME_TAKEN;
        }
    }

    auto saved = saved_player_users.find(player_name);
    if (saved != saved_player_users.end() && !saved->second.empty() && saved->second != username) {
        return JoinStatus::NOT_AUTHORIZED;
    }

    if (playing_clients.size() + pending_joins.size() >= max_players) {
        return JoinStatus::GAME_FULL;
    }

    const uint32_t client_id = handler->id();
    handler->enter_game(input_queue);
    clients.emplace(client_id, std::move(handler));
    pending_joins.emplace(client_id, PendingJoin{username, player_name, appearance});
    return JoinStatus::SUCCESS;
}

void ClientsMonitor::respond_join(uint32_t client_id, JoinStatus status,
                                  const std::string& player_name, const std::string& username,
                                  const ServerMessage& response) {
    std::lock_guard<std::mutex> lock(mtx);

    PlayerAppearance appearance{};
    auto pending_it = pending_joins.find(client_id);
    if (pending_it != pending_joins.end()) {
        appearance = pending_it->second.appearance;
    }
    pending_joins.erase(client_id);

    auto it = clients.find(client_id);
    if (it == clients.end()) {
        return;
    }

    if (status == JoinStatus::SUCCESS) {
        confirm_join_locked(client_id, username, player_name, appearance);
    }

    it->second->push_event(response);
}

void ClientsMonitor::confirm_join_locked(uint32_t client_id, const std::string& username,
                                         const std::string& player_name,
                                         const PlayerAppearance& appearance) {
    playing_clients.insert(client_id);
    joined_names.insert(player_name);
    name_by_client[client_id] = player_name;

    if (!username.empty()) {
        joined_users.insert(username);
        user_by_client[client_id] = username;
        saved_player_users[player_name] = username;
        if (player_appearances.count(username) == 0) {
            // cppcheck-suppress stlFindInsert
            player_appearances[username] = appearance;
        }
    }
}

bool ClientsMonitor::send(uint32_t client_id, const ServerMessage& message) {
    std::lock_guard<std::mutex> lock(mtx);

    auto it = clients.find(client_id);
    if (it == clients.end()) {
        return false;
    }

    it->second->push_event(message);
    return true;
}

bool ClientsMonitor::deliver_to_playing(uint32_t client_id, const ServerMessage& message) {
    std::lock_guard<std::mutex> lock(mtx);

    auto it = clients.find(client_id);
    if (it == clients.end() || playing_clients.count(client_id) == 0) {
        return false;
    }

    it->second->push_event(message);
    return true;
}

void ClientsMonitor::broadcast_to_playing(const ServerMessage& message) {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& [client_id, client]: clients) {
        if (playing_clients.count(client_id) == 0) {
            continue;
        }
        client->push_event(message);
    }
}

std::vector<std::unique_ptr<ClientHandler>> ClientsMonitor::reap_dead(
        std::vector<std::string>& dead_users) {
    std::lock_guard<std::mutex> lock(mtx);

    std::vector<std::unique_ptr<ClientHandler>> dead;
    for (auto it = clients.begin(); it != clients.end();) {
        if (!it->second->is_disconnected()) {
            ++it;
            continue;
        }

        const uint32_t client_id = it->first;
        std::string dead_username;

        auto pending_it = pending_joins.find(client_id);
        if (pending_it != pending_joins.end()) {
            dead_username = pending_it->second.username;
            pending_joins.erase(pending_it);
        }

        playing_clients.erase(client_id);

        auto name_it = name_by_client.find(client_id);
        if (name_it != name_by_client.end()) {
            joined_names.erase(name_it->second);
            name_by_client.erase(name_it);
        }

        auto user_it = user_by_client.find(client_id);
        if (user_it != user_by_client.end()) {
            if (dead_username.empty()) {
                dead_username = user_it->second;
            }
            joined_users.erase(user_it->second);
            user_by_client.erase(user_it);
        }

        if (!dead_username.empty()) {
            dead_users.push_back(std::move(dead_username));
        }

        dead.push_back(std::move(it->second));
        it = clients.erase(it);
    }

    return dead;
}

std::vector<std::unique_ptr<ClientHandler>> ClientsMonitor::reap_dead() {
    std::vector<std::string> unused_users;
    return reap_dead(unused_users);
}

std::vector<std::string> ClientsMonitor::connected_users() {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<std::string> user_list;
    user_list.reserve(user_by_client.size());
    for (const auto& entry: user_by_client) {
        if (!entry.second.empty()) {
            user_list.push_back(entry.second);
        }
    }
    return user_list;
}

void ClientsMonitor::stop_all() {
    std::lock_guard<std::mutex> lock(mtx);

    for (auto& entry: clients) {
        entry.second->stop();
    }
}

void ClientsMonitor::join_all() {
    std::vector<ClientHandler*> to_join;
    {
        std::lock_guard<std::mutex> lock(mtx);
        to_join.reserve(clients.size());
        for (const auto& entry: clients) {
            // cppcheck-suppress useStlAlgorithm
            to_join.push_back(entry.second.get());
        }
    }

    for (ClientHandler* client: to_join) {
        client->join();
    }
}

std::size_t ClientsMonitor::client_count() {
    std::lock_guard<std::mutex> lock(mtx);
    return clients.size();
}

bool ClientsMonitor::is_full() {
    std::lock_guard<std::mutex> lock(mtx);
    return playing_clients.size() + pending_joins.size() >= max_players;
}

bool ClientsMonitor::has_player_name(const std::string& name) {
    std::lock_guard<std::mutex> lock(mtx);

    if (joined_names.count(name) != 0) {
        return true;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& entry: pending_joins) {
        if (entry.second.player_name == name) {
            return true;
        }
    }

    return false;
}

bool ClientsMonitor::has_user(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);
    if (!owner_user_val.empty() && owner_user_val == username) {
        return true;
    }
    for (const auto& [player_name, user]: saved_player_users) {
        if (user == username) {
            return true;
        }
    }
    return false;
}

std::string ClientsMonitor::player_name_for_user(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);

    for (const auto& [player_name, user]: saved_player_users) {
        if (user == username) {
            return player_name;
        }
    }

    if (!owner_user_val.empty() && owner_user_val == username) {
        return owner_name_val;
    }

    return "";
}

PlayerAppearance ClientsMonitor::player_appearance_for_user(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);

    // cppcheck-suppress useStlAlgorithm
    for (const auto& entry: saved_player_users) {
        if (entry.second == username) {
            auto it = player_appearances.find(username);
            if (it != player_appearances.end()) {
                return it->second;
            }
        }
    }

    if (!owner_user_val.empty() && owner_user_val == username) {
        auto it = player_appearances.find(username);
        if (it != player_appearances.end()) {
            return it->second;
        }
        return owner_appearance_val;
    }

    return PlayerAppearance{};
}

bool ClientsMonitor::is_user_connected(const std::string& username) {
    std::lock_guard<std::mutex> lock(mtx);
    return joined_users.count(username) != 0;
}

bool ClientsMonitor::is_multiplayer() {
    std::lock_guard<std::mutex> lock(mtx);
    return multiplayer_mode;
}

bool ClientsMonitor::is_owner(uint32_t client_id) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = user_by_client.find(client_id);
    if (it != user_by_client.end() && !owner_user_val.empty()) {
        return it->second == owner_user_val;
    }
    auto name_it = name_by_client.find(client_id);
    if (name_it != name_by_client.end()) {
        return name_it->second == owner_name_val;
    }
    return false;
}

void ClientsMonitor::enable_multiplayer() {
    std::lock_guard<std::mutex> lock(mtx);
    multiplayer_mode = true;
}

const std::string& ClientsMonitor::owner_name() const { return owner_name_val; }

const std::string& ClientsMonitor::owner_username() const { return owner_user_val; }
