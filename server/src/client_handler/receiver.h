#ifndef SERVER_RECEIVER_H
#define SERVER_RECEIVER_H

#include <cstdint>
#include <functional>
#include <map>

#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/protocol/server_protocol.h"
#include "../../../common/queue.h"
#include "../../../common/thread.h"

#include "command_router.h"
#include "game_command.h"
#include "lobby_command.h"

// Hilo encargado de deserializar comandos entrantes desde el socket y encolarlos en la queue
// destino correspondiente al modo actual del cliente.
class Receiver: public Thread {
public:
    // Inicializa el receptor con el ID de cliente, el protocolo de red y la queue del lobby.
    Receiver(uint32_t client_id, ServerProtocol& protocol, Queue<LobbyCommand>& lobby_queue);

    // Cambia el destino de los comandos de partida y activa el modo partida.
    void enter_game(Queue<GameCommand>& new_game_queue);

    // Bucle principal de recepción y procesamiento de comandos.
    virtual void run() override;

    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;

private:
    uint32_t client_id;
    ServerProtocol& protocol;
    CommandRouter router;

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
    void handle_enable_multiplayer();
};

#endif  // SERVER_RECEIVER_H
