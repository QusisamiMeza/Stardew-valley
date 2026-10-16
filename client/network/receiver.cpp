#include "receiver.h"

ReceiverThread::ReceiverThread(Queue<WorldSnapshot>& receive_queue, ClientProtocol& protocol)
    : receive_queue(receive_queue), protocol(protocol) {}

void ReceiverThread::run() {
    while (should_keep_running()) {
        try {
            WorldSnapshot snapshot = protocol.receive_world_snapshot();
            receive_queue.push(snapshot);
        } catch (const std::exception& e) {
            break;
        }
    }
}