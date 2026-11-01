#ifndef SENDER_H
#define SENDER_H

#include "client_protocol.h"
#include "outgoing_command.h"
#include "queue.h"
#include "thread.h"
struct CommandSender {
    ClientProtocol& protocol;

    explicit CommandSender(ClientProtocol& p): protocol(p) {}

    void operator()(MoveInput& input) { protocol.send_move_input(input); }

    void operator()(Action& action) { protocol.send_action(action); }
};

class SenderThread: public Thread {
private:
    Queue<OutgoingCommand>& send_queue;
    CommandSender command_sender;

public:
    SenderThread(Queue<OutgoingCommand>& send_queue, ClientProtocol& protocol);

    void run() override;
};

#endif  // SENDER_H
