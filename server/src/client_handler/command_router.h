#ifndef SERVER_COMMAND_ROUTER_H
#define SERVER_COMMAND_ROUTER_H

#include <atomic>
#include <cstdint>

#include "../../../common/queue.h"

#include "game_command.h"
#include "lobby_command.h"

// Decide a que queue pertenece cada comando segun el modo del cliente
// (lobby o partida). No conoce el socket ni la validacion de tokens.
class CommandRouter {
public:
    explicit CommandRouter(Queue<LobbyCommand>& lobby_queue);

    // Cambia el destino de los comandos de partida y activa el modo juego.
    void enter_game(Queue<GameCommand>& new_game_queue);

    // Encola un comando de lobby. Se descarta si el cliente ya esta en partida.
    void route_lobby(LobbyCommand&& command);

    // Encola un comando de partida. Se descarta si el cliente esta en el lobby.
    void route_game(GameCommand&& command);

    CommandRouter(const CommandRouter&) = delete;
    CommandRouter& operator=(const CommandRouter&) = delete;

private:
    enum class Mode : uint8_t { LOBBY, GAME };

    Queue<LobbyCommand>& lobby_queue;
    std::atomic<Queue<GameCommand>*> game_queue;
    std::atomic<Mode> mode;
};

#endif  // SERVER_COMMAND_ROUTER_H
