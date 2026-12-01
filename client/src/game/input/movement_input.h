#ifndef MOVEMENT_INPUT_H
#define MOVEMENT_INPUT_H

#include <map>

#include <SDL2/SDL.h>

#include "messages/move_input.h"

class MovementInput {
public:
    MovementInput();

    // true si la direccion cambio y la deja en out, sin enabled no hay movimiento
    bool changed(MoveInput& out, bool enabled);

private:
    std::map<SDL_Scancode, MoveInput> move_keys;
    MoveInput last_sent{0.0f, 0.0f};
};

#endif  // MOVEMENT_INPUT_H
