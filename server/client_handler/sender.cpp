#include "sender.h"

#include <exception>
#include <iostream>

Sender::Sender(ServerProtocol& protocol, Queue<WorldSnapshot>& output_queue):
        protocol(protocol), output_queue(output_queue) {}

void Sender::run() {
    while (should_keep_running()) {
        try {
            WorldSnapshot snapshot = output_queue.pop();
            protocol.send_world_snapshot(snapshot);
        } catch (const ClosedQueue&) {
            break;
        } catch (const std::exception& err) {
            std::cerr << "Sender: error inesperado enviando snapshot: " << err.what() << "\n";
            break;
        }
    }
}
