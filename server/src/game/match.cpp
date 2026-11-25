#include "match.h"

#include <exception>
#include <utility>
#include <vector>

#include "../../../common/protocol/protocol_enums.h"

#include "clients_monitor.h"

Match::Match(Map initial_map, std::string game_name, std::string invite_code, std::string map_id,
             std::shared_ptr<SaveRepository> saves, GameSave initial_save,
             std::string owner_username, GameConfig game_config, UsersMonitor* users):
        game_name(std::move(game_name)),
        invite_code(std::move(invite_code)),
        map_id(std::move(map_id)),
        game_info{this->game_name, initial_save.owner_name, initial_save.owner_appearance,
                  initial_save.multiplayer},
        config(std::move(game_config)),
        users(users),
        input_queue(),
        clients(input_queue, initial_save, std::move(owner_username), config),
        game_loop(input_queue, std::move(initial_map), this->game_name, *this, std::move(saves),
                  std::move(initial_save), config) {
    game_info.game_name = this->game_name;
}

GameInfo Match::get_game_info() {
    GameInfo info = game_info;
    info.game_name = game_name;
    info.multiplayer = clients.is_multiplayer();
    return info;
}

const std::string& Match::get_invite_code() const { return invite_code; }

const std::string& Match::get_game_name() const { return game_name; }

bool Match::is_multiplayer() { return clients.is_multiplayer(); }

std::string Match::owner_name() { return clients.owner_name(); }

std::string Match::owner_username() { return clients.owner_username(); }

bool Match::has_user(const std::string& username) { return clients.has_user(username); }

std::string Match::player_name_for_user(const std::string& username) {
    return clients.player_name_for_user(username);
}

PlayerAppearance Match::player_appearance_for_user(const std::string& username) {
    return clients.player_appearance_for_user(username);
}

bool Match::is_user_connected(const std::string& username) {
    return clients.is_user_connected(username);
}
void Match::start() { game_loop.start(); }

void Match::stop() {
    game_loop.stop();
    try {
        input_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }

    clients.stop_all();
    if (users != nullptr) {
        std::vector<std::string> remaining_users = clients.connected_users();
        for (const auto& username: remaining_users) {
            users->logout(username);
        }
    }
}

void Match::join() {
    game_loop.join();
    clients.join_all();
}

JoinStatus Match::reserve_client(std::unique_ptr<ClientHandler>& handler,
                                 const std::string& username, const std::string& player_name,
                                 const PlayerAppearance& appearance) {
    return clients.reserve_client(handler, username, player_name, appearance);
}

void Match::enqueue(const GameCommand& command) { input_queue.push(command); }

Queue<GameCommand>& Match::get_input_queue() { return input_queue; }

const std::string& Match::get_map_name() const { return map_id; }

bool Match::is_full() { return clients.is_full(); }

bool Match::has_player_name(const std::string& name) { return clients.has_player_name(name); }

void Match::broadcast(const WorldSnapshot& snapshot) {
    clients.broadcast_to_playing(ServerMessage(snapshot));
}

void Match::broadcast_events(const GameEvents& events) {
    clients.broadcast_to_playing(ServerMessage(events));
}

std::size_t Match::client_count() { return clients.client_count(); }

std::size_t Match::connected_client_count() { return clients.client_count(); }

void Match::on_tick() {
    std::vector<std::string> dead_users;
    std::vector<std::unique_ptr<ClientHandler>> dead = clients.reap_dead(dead_users);

    if (users != nullptr) {
        for (const auto& username: dead_users) {
            users->logout(username);
        }
    }

    for (auto& handler: dead) {
        const uint32_t client_id = handler->id();
        handler->stop();
        handler->join();
        notify_player_left(client_id);
    }
}

void Match::send_inventory(uint32_t client_id, const Inventory& inventory) {
    clients.send(client_id, ServerMessage(inventory));
}

void Match::send_chest_contents(uint32_t client_id, const ChestContents& contents) {
    clients.send(client_id, ServerMessage(contents));
}

void Match::respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                         const std::string& username) {
    if (status != JoinStatus::SUCCESS && !username.empty() && users != nullptr) {
        users->logout(username);
    }
    clients.respond_join(client_id, status, player_name, username,
                         ServerMessage(JoinResponse{status, client_id, invite_code, map_id}));
}

void Match::notify_player_left(uint32_t client_id) {
    try {
        input_queue.push(GameCommand{client_id, PlayerLeft{}});
    } catch (const ClosedQueue&) {
        // ...
    }
}

void Match::deliver_chat(uint32_t client_id, const ChatMessage& message) {
    clients.deliver_to_playing(client_id, ServerMessage(message));
}

void Match::broadcast_chat(const ChatMessage& message) {
    clients.broadcast_to_playing(ServerMessage(message));
}

void Match::broadcast_community_center_status(const CommunityCenterStatus& status) {
    clients.broadcast_to_playing(ServerMessage(status));
}

void Match::send_community_center_status(uint32_t client_id, const CommunityCenterStatus& status) {
    clients.send(client_id, ServerMessage(status));
}

bool Match::enable_multiplayer(uint32_t client_id) {
    if (!clients.is_owner(client_id)) {
        clients.send(client_id, ServerMessage(MultiplayerStatus{JoinStatus::NOT_AUTHORIZED, ""}));
        return false;
    }

    if (clients.is_multiplayer()) {
        clients.send(client_id, ServerMessage(MultiplayerStatus{JoinStatus::SUCCESS, invite_code}));
        return false;
    }

    clients.enable_multiplayer();
    clients.send(client_id, ServerMessage(MultiplayerStatus{JoinStatus::SUCCESS, invite_code}));
    return true;
}
