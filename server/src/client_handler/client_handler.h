#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>
#include <cstdint>

#include "../../../common/protocol/server_protocol.h"
#include "../../../common/queue.h"
#include "../../../common/socket.h"

#include "receiver.h"
#include "sender.h"
#include "server_message.h"

// Gestiona la conexión de un cliente individual, administrando la comunicación por red
// y sus hilos de emisión y recepción.
class ClientHandler {
public:
    // Inicializa el gestor con su socket, ID de cliente y queue de comandos de destino.
    ClientHandler(Socket socket, uint32_t client_id, Queue<IncomingCommand>& input_queue);

    // Inicia los hilos de recepción y envío.
    void start();

    // Detiene los hilos y cierra la queue de salida.
    void stop();

    // Espera la finalización de los hilos activos.
    void join();

    // Retorna el ID asignado al cliente.
    uint32_t id() const;

    // Retorna true si la conexión sigue operativa.
    bool is_alive() const;

    // Retorna true si se detectó desconexión o falla en alguno de los hilos de red.
    bool is_disconnected() const;

    // Enqueue un mensaje saliente para ser enviado al cliente.
    void push_event(const ServerMessage& message);

    // Redirige la receiver queue donde se depositan los comandos entrantes del cliente.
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

#endif  // CLIENT_HANDLER_H
