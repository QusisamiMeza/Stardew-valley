#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>
#include <cstdint>
#include "receiver.h"
#include "sender.h"
#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/server_protocol.h"

// Representa a un cliente conectado. Tiene ownership del socket/protocolo, de su
// queue de salida y de los threads de recepcion y envio.
//
// El Receiver solo lee y el Sender solo escribe,
// por lo que ambos pueden usar el mismo socket en simultaneo.
class ClientHandler {
public:
    ClientHandler(Socket socket, uint32_t client_id, Queue<IncomingCommand>& input_queue);

    void start();
    void stop();
    void join();

    uint32_t id() const;
    bool is_alive() const;

    // True si alguno de los threads termino/desconecto/error
    bool is_disconnected() const;

    // El game loop deja aca el estado que se le envia a este cliente.
    void push_event(const WorldSnapshot& snapshot);

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;

private:
    uint32_t client_id;
    ServerProtocol protocol;
    Queue<WorldSnapshot> output_queue;


    Receiver receiver;
    Sender sender;

};

#endif // CLIENT_HANDLER_H
