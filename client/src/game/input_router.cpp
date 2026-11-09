#include "input_router.h"

#include <utility>

#include <SDL2/SDL.h>

InputRouter::InputRouter(ClientNetwork& network): network(network) {}

void InputRouter::add_layer(std::unique_ptr<InputLayer> layer) {
    layers.push_back(std::move(layer));
}

InputRouter::Result InputRouter::process() {
    Result result = Result::continue_game;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            result = Result::quit_application;
            continue;
        }

        for (const auto& layer: layers) {
            // cppcheck-suppress useStlAlgorithm
            if (layer->handle_event(event)) {
                break;
            }
        }
    }

    MoveInput move;
    if (movement.changed(move)) {
        network.send_command_move(move);
    }

    return result;
}
