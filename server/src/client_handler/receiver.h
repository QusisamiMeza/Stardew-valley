#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>

#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/protocol/server_protocol.h"
#include "../../../common/queue.h"
#include "../../../common/thread.h"

#include "incoming_command.h"

// Hilo encargado de deserializar comandos entrantes desde el socket y encolarlos en la queue
// destino.
class Receiver: public Thread {
public:
    // Inicializa el receptor con el ID de cliente, el protocolo de red y la queue activa.
    Receiver(uint32_t client_id, ServerProtocol& protocol,
             std::atomic<Queue<IncomingCommand>*>& active_queue);

    // Bucle principal de recepción y procesamiento de comandos.
    virtual void run() override;

    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;

private:
    uint32_t client_id;
    ServerProtocol& protocol;

    // Referencia a la queue destino. Puede ser redirigida desde el lobby hacia una partida activa.
    std::atomic<Queue<IncomingCommand>*>& active_queue;

    // Encola un comando procesado en la queue activa actual.
    void push_command(IncomingCommand&& command);

    std::map<CommandType, std::function<void()>> handlers;

    void register_handlers();
    void handle_move_input();
    void handle_action();
    void handle_create_game();
    void handle_join_game();
    void handle_chat();
    void handle_cheat();
    void handle_list_worlds();
    void handle_list_games();
    void handle_end_day_ok();
};

#endif  // SERVER_RECEIVER_H
