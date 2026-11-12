#ifndef CHEAT_INPUT_H
#define CHEAT_INPUT_H

#include <unordered_map>

#include <SDL2/SDL.h>

#include "../../network/client_network.h"

#include "input_layer.h"

class CheatInput: public InputLayer {
public:
    explicit CheatInput(ClientNetwork& network);

    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    std::unordered_map<SDL_Keycode, Cheat> bindings;
};

#endif  // CHEAT_INPUT_H
