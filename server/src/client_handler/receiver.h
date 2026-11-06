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
    enum class Mode : uint8_t { LOBBY, GAME };

    uint32_t client_id;
    ServerProtocol& protocol;

    Queue<LobbyCommand>& lobby_queue;
    std::atomic<Queue<GameCommand>*> game_queue;
    std::atomic<Mode> mode;

    // Encola un comando en la queue del lobby. Se descarta si el cliente ya esta en partida.
    void push_lobby_command(LobbyCommand&& command);

    // Encola un comando en la queue de la partida. Se descarta si el cliente esta en el lobby.
    void push_game_command(GameCommand&& command);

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
