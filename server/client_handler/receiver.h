#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>
#include <functional>
#include <map>

#include "../../common/queue.h"
#include "../../common/thread.h"
#include "../../common/protocol/protocol_enums.h"
#include "../../common/protocol/server_protocol.h"
#include "incoming_command.h"

// Thread que lee comandos del socket de un cliente y los encola en la
// queue compartida de la partida. Solo el game loop la consume.
//
// Mapa (CommandType -> handler): agregar un comando nuevo es registrar otro handler, sin tocar el loop de recepcion.
class Receiver : public Thread {
public:
    Receiver(uint32_t client_id, ServerProtocol& protocol, Queue<IncomingCommand>& input_queue,
             std::function<void()> on_disconnect);

    virtual void run() override;

    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;

private:
    uint32_t client_id;
    ServerProtocol& protocol;
    Queue<IncomingCommand>& input_queue;
    std::function<void()> on_disconnect;

    std::map<CommandType, std::function<void()>> handlers;

    void register_handlers();
    void handle_move_input();
};

#endif // SERVER_RECEIVER_H
