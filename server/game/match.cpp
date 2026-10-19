#include "match.h"

#include <algorithm>
#include <exception>
#include <utility>

Match::Match():
        input_queue(),
        game_loop(input_queue,
                  [this](const WorldSnapshot& snapshot) { broadcast(snapshot); },
                  [this]() { on_tick(); }) {}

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
    for (auto& client : clients) {
        client->stop();
    }
}

void Match::join() {
    game_loop.join();

    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& client : clients) {
        client->join();
    }
}

void Match::add_client(Socket socket, uint32_t client_id) {
    auto handler = std::make_unique<ClientHandler>(std::move(socket), client_id, input_queue);
    // Antes de start(): el alta llega a la queue antes que cualquier input.
    notify_game_loop(client_id, PlayerJoined{});
    handler->start();

    std::lock_guard<std::mutex> lock(clients_mtx);
    clients.push_back(std::move(handler));
}

void Match::broadcast(const WorldSnapshot& snapshot) {
    std::lock_guard<std::mutex> lock(clients_mtx);
    for (auto& client : clients) {
        client->push_event(snapshot);
    }
}

std::size_t Match::client_count() const {
    std::lock_guard<std::mutex> lock(clients_mtx);
    return clients.size();
}

void Match::on_tick() {
    std::lock_guard<std::mutex> lock(clients_mtx);
    reap_dead_clients_locked();
}

void Match::reap_dead_clients_locked() {
    clients.erase(std::remove_if(clients.begin(), clients.end(),
                                 [this](const std::unique_ptr<ClientHandler>& client) {
                                     if (!client->is_disconnected()) {
                                         return false;
                                     }
                                     // Orden importante: stop() cierra la output_queue
                                     // (desbloquea Sender en pop) y el protocolo
                                     // (desbloquea Receiver en recvall / Sender en send);
                                     // recien ahi join() no se cuelga.
                                     client->stop();
                                     client->join();
                                     notify_game_loop(client->id(), PlayerLeft{});
                                     return true;
                                 }),
                  clients.end());
}

void Match::notify_game_loop(uint32_t client_id, std::variant<PlayerJoined, PlayerLeft> event) {
    // El `type` no se usa para los eventos internos: el game loop despacha
    // por el payload.
    IncomingCommand command{client_id, CommandType::JOIN_GAME, MoveInput{}};
    std::visit([&command](auto e) { command.payload = e; }, event);
    try {
        input_queue.push(command);
    } catch (const ClosedQueue&) {
        // El match se esta apagando: el mundo ya no importa.
    }
}
