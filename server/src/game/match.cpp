#include "match.h"

#include <exception>
#include <utility>

Match::Match(const Map& initial_map, std::string code,
             std::function<void(uint32_t)> on_client_left):
        game_code(std::move(code)),
        input_queue(),
        game_loop(input_queue, initial_map, game_code, *this),
        on_client_left(std::move(on_client_left)) {}

void Match::start() { game_loop.start(); }

void Match::stop() {
    // Frenar al game loop y cerrar la queue compartida: los Receiver que
    // intenten encolar reciben ClosedQueue y terminan.
    game_loop.stop();
    try {
        input_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }

    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& [id, client] : clients) {
        client->stop();
    }
}

void Match::join() {
    game_loop.join();

    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& [id, client] : clients) {
        client->join();
    }
}

void Match::add_client(std::unique_ptr<ClientHandler> handler) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    const uint32_t client_id = handler->id();
    // Sin start() aca: el lobby ya arranco el handler en accept_client
    clients.emplace(client_id, std::move(handler));
}

void Match::enqueue(const IncomingCommand& command) { input_queue.push(command); }

void Match::broadcast(const WorldSnapshot& snapshot) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    for (const auto& [id, client] : clients) {
        if (playing_clients.count(id) == 0) {
            // Todavia no hizo join: no le toca estado del mundo.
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
    std::vector<uint32_t> left;
    {
        std::lock_guard<std::mutex> lock(clients_mtx);
        left = reap_dead_clients_locked();
    }
    // Fuera del lock: el callback toma el mutex del monitor (evita deadlock).
    for (uint32_t client_id : left) {
        on_client_left(client_id);
    }
}

void Match::respond_join(uint32_t client_id, JoinStatus status) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    auto it = clients.find(client_id);

    if (it == clients.end()) {
        // El cliente se desconecto antes de que el game loop procesara su
        // join: no hay a quien responder (ni a quien marcar como unido).
        return;
    }

    if (status == JoinStatus::SUCCESS) {
        playing_clients.insert(client_id);
    }

    it->second->push_event(ServerMessage(JoinResponse{status, client_id, game_code}));
}

void Match::notify_player_left(uint32_t client_id) {
    try {
        input_queue.push(IncomingCommand{client_id, PlayerLeft{}});
    } catch (const ClosedQueue&) {
        // El match se esta apagando: el mundo ya no importa.
    }
}

std::vector<uint32_t> Match::reap_dead_clients_locked() {
    std::vector<uint32_t> left;
    for (auto it = clients.begin(); it != clients.end();) {
        ClientHandler& client = *it->second;
        if (!client.is_disconnected()) {
            ++it;
            continue;
        }
        // stop() antes de join(): desbloquea los threads del cliente.
        client.stop();
        client.join();
        notify_player_left(it->first);
        playing_clients.erase(it->first);
        left.push_back(it->first);
        it = clients.erase(it);
    }
    return left;
}
