#include "sender.h"

#include <variant>

SenderThread::SenderThread(Queue<OutgoingCommand>& send_queue, ClientProtocol& protocol):
        send_queue(send_queue), command_sender(protocol) {}

void SenderThread::run() {
    while (should_keep_running()) {
        try {
            OutgoingCommand command = send_queue.pop();
            // TODO: si el protocolo tuviera un unico send() sobrecargado por
            // tipo, en vez de send_move_input/send_action, el CommandSender
            // se reduciria a una sola lambda generica y no habria que tocarlo
            // cada vez que se agrega un comando.
            std::visit(command_sender, command);
        } catch (const std::exception& e) {
            break;  // o notificar que se cierra(?)
        }
    }
}
