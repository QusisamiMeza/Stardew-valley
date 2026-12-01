#ifndef SENDER_H
#define SENDER_H

#include "client_protocol.h"
#include "outgoing_command.h"
#include "queue.h"
#include "thread.h"

struct CommandSender {
    ClientProtocol& protocol;

    explicit CommandSender(ClientProtocol& p);

    void operator()(MoveInput& input);
    void operator()(Action& action);
    void operator()(EnableMultiplayer& command);
    void operator()(ChatMessage& message);
    void operator()(Cheat& cheat);
    void operator()(EndDayOk& command);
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
