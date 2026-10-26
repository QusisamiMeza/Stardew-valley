#include "sender.h"

SenderThread::SenderThread(Queue<MoveInput>& send_queue, ClientProtocol& protocol):
        send_queue(send_queue), protocol(protocol) {}

void SenderThread::run() {
    while (should_keep_running()) {
        try {
            MoveInput input = send_queue.pop();
            protocol.send_move_input(input);
        } catch (const std::exception& e) {
            break;  // o notificar que se cierra(?)
        }
    }
}
