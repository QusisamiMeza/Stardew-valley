#include "command_router.h"

#include <utility>

CommandRouter::CommandRouter(Queue<LobbyCommand>& lobby_queue):
        lobby_queue(lobby_queue), game_queue(nullptr), mode(Mode::LOBBY) {}

void CommandRouter::enter_game(Queue<GameCommand>& new_game_queue) {
    game_queue.store(&new_game_queue, std::memory_order_release);
    mode.store(Mode::GAME, std::memory_order_release);
}

void CommandRouter::route_lobby(LobbyCommand&& command) {
    if (mode.load(std::memory_order_acquire) != Mode::LOBBY) {
        return;
    }
    lobby_queue.push(command);
}

void CommandRouter::route_game(GameCommand&& command) {
    if (mode.load(std::memory_order_acquire) != Mode::GAME) {
        return;
    }

    Queue<GameCommand>* queue = game_queue.load(std::memory_order_acquire);
    if (queue == nullptr) {
        return;
    }
    queue->push(command);
}
