#include "command_router.h"

#include <utility>

CommandRouter::CommandRouter(Queue<LobbyCommand>& lobby_queue):
        lobby_queue(lobby_queue), game_queue(nullptr), mode(Mode::LOBBY) {}

void CommandRouter::enter_game(Queue<GameCommand>& new_game_queue) {
    game_queue = &new_game_queue;
    mode = Mode::GAME;
}

void CommandRouter::route_lobby(LobbyCommand&& command) {
    if (mode != Mode::LOBBY) {
        return;
    }
    lobby_queue.push(std::move(command));
}

void CommandRouter::route_game(GameCommand&& command) {
    if (mode != Mode::GAME) {
        return;
    }

    Queue<GameCommand>* queue = game_queue.load();
    if (queue == nullptr) {
        return;
    }
    queue->push(std::move(command));
}
