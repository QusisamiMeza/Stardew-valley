#include "client_handler.h"

#include <utility>

ClientHandler::ClientHandler(Socket socket, uint32_t client_id,
                             Queue<IncomingCommand>& input_queue):
        client_id(client_id),
        protocol(std::move(socket)),
        output_queue(),
        active_queue(&input_queue),
        receiver(client_id, protocol, active_queue),
        sender(protocol, output_queue) {}

void ClientHandler::start() {
    receiver.start();
    sender.start();
}

void ClientHandler::stop() {
    try {
        output_queue.close();
    } catch (const std::exception&) {
        // Ya estaba cerrada.
    }

    protocol.close();
    receiver.stop();
    sender.stop();
}

void ClientHandler::join() {
    receiver.join();
    sender.join();
}

uint32_t ClientHandler::id() const { return client_id; }

bool ClientHandler::is_alive() const { return receiver.is_alive() || sender.is_alive(); }

bool ClientHandler::is_disconnected() const { return !receiver.is_alive() || !sender.is_alive(); }

void ClientHandler::push_event(const ServerMessage& message) {
    try {
        output_queue.push(message);
    } catch (const ClosedQueue&) {
        // El cliente ya se desconecto: se descarta el mensaje.
    }
}

void ClientHandler::set_target_queue(Queue<IncomingCommand>& new_queue) {
    active_queue.store(&new_queue, std::memory_order_release);
}
