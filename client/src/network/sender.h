#ifndef SENDER_H
#define SENDER_H

#include "client_protocol.h"
#include "outgoing_command.h"
#include "queue.h"
#include "thread.h"

struct CommandSender {
    ClientProtocol& protocol;

    explicit CommandSender(ClientProtocol& p);

    // Envia el movimiento
    void operator()(MoveInput& input);
    // Envia la accion
    void operator()(Action& action);
    // Envia el pedido de multijugador
    void operator()(EnableMultiplayer& command);
    // Envia el mensaje de chat
    void operator()(ChatMessage& message);
    // Envia el cheat
    void operator()(Cheat& cheat);
    // Envia el OK de fin de dia
    void operator()(EndDayOk& command);
};

class SenderThread: public Thread {
private:
    Queue<OutgoingCommand>& send_queue;
    CommandSender command_sender;

public:
    SenderThread(Queue<OutgoingCommand>& send_queue, ClientProtocol& protocol);

    // Envia al server los comandos encolados
    void run() override;
};

#endif  // SENDER_H
