#include "sender.h"

#include <variant>

CommandSender::CommandSender(ClientProtocol& p): protocol(p) {}

void CommandSender::operator()(MoveInput& input) { protocol.send_move_input(input); }

void CommandSender::operator()(Action& action) { protocol.send_action(action); }

void CommandSender::operator()(EnableMultiplayer& /*command*/) {
    protocol.send_enable_multiplayer();
}

void CommandSender::operator()(ChatMessage& message) { protocol.send_chat_message(message); }

void CommandSender::operator()(Cheat& cheat) { protocol.send_cheat(cheat); }

void CommandSender::operator()(EndDayOk& /*command*/) { protocol.send_end_day_ok(); }

SenderThread::SenderThread(Queue<OutgoingCommand>& send_queue, ClientProtocol& protocol):
        send_queue(send_queue), command_sender(protocol) {}

void SenderThread::run() {
    while (should_keep_running()) {
        try {
            OutgoingCommand command = send_queue.pop();
            std::visit(command_sender, command);
        } catch (const std::exception& e) {
            break;
        }
    }
}
