#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

#include <atomic>
#include <cstdint>
#include <mutex>

#include "receiver.h"
#include "sender.h"
#include "../../common/queue.h"
#include "../../common/socket.h"
#include "../../common/protocol/messages/world_snapshot.h"
#include "../../common/protocol/server_protocol.h"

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

    // El Receiver marca este flag al terminar (desconexion, protocolo
    // invalido o error). El Match lo consulta en cada tick para hacer reap.
    bool is_disconnected() const;

    // El game loop deja aca el estado que se le envia a este cliente.
    void push_event(const WorldSnapshot& snapshot);

    ClientHandler(const ClientHandler&) = delete;
    ClientHandler& operator=(const ClientHandler&) = delete;

private:
    uint32_t client_id;
    ServerProtocol protocol;
    Queue<WorldSnapshot> output_queue;

    // Señal de desconexion. El flag es atomico para que el thread del
    // Receiver lo setee sin tocar el mutex de la Match (evita deadlocks).
    std::atomic<bool> disconnected;
    std::once_flag output_close_flag;

    Receiver receiver;
    Sender sender;

    // Cierra la output_queue una sola vez (stop() y el aviso del Receiver
    // pueden competir).
    void close_output_once();

    // Lo llama el Receiver al salir: setea el flag y cierra la queue de
    // salida para desbloquear al Sender.
    void on_receiver_exit();
};

#endif // CLIENT_HANDLER_H
