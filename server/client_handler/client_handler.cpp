#include "client_handler.h"

#include <utility>

ClientHandler::ClientHandler(Socket socket, uint32_t client_id, Queue<IncomingCommand>& input_queue):
        client_id(client_id),
        protocol(std::move(socket)),
        output_queue(),
        disconnected(false),
        receiver(client_id, protocol, input_queue, [this]() { on_receiver_exit(); }),
        sender(protocol, output_queue) {}

void ClientHandler::start() {
    receiver.start();
    sender.start();
}

void ClientHandler::stop() {
    // Cerrar la queue de salida desbloquea al Sender (pop) y cerrar el
    // protocolo desbloquea al Receiver (recvall) y a un Sender trabado en
    // send. Luego stop().
    close_output_once();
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

bool ClientHandler::is_disconnected() const { return disconnected.load(); }

void ClientHandler::close_output_once() {
    std::call_once(output_close_flag, [this]() {
        try {
            output_queue.close();
        } catch (const std::exception&) {
            // Ya estaba cerrada.
        }
    });
}

void ClientHandler::on_receiver_exit() {
    disconnected.store(true);
    close_output_once();
}

void ClientHandler::push_event(const WorldSnapshot& snapshot) {
    try {
        output_queue.push(snapshot);
    } catch (const ClosedQueue&) {
        // El cliente ya se desconecto: se descarta el snapshot.
    }
}
