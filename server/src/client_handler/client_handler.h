#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>
#include <cstdint>
#include "receiver.h"
#include "sender.h"
#include "../../../common/queue.h"
#include "../../../common/socket.h"
#include "../../../common/protocol/server_protocol.h"
#include "server_message.h"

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

    // El game loop deja aca los mensajes que se le envian a este cliente
    // (snapshots, JoinResponse): ver server_message.h.
    void push_event(const ServerMessage& message);

    // Redirige el Receiver a la input_queue del Match una vez aceptado el
    // handshake. Hasta entonces apunta a la lobby_queue del monitor.
    void set_target_queue(Queue<IncomingCommand>& new_queue);

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;

private:
    uint32_t client_id;
    ServerProtocol protocol;
    Queue<ServerMessage> output_queue;
    std::atomic<Queue<IncomingCommand>*> active_queue;

    Receiver receiver;
    Sender sender;
};

#endif // CLIENT_HANDLER_H
