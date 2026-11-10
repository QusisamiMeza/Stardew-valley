#include "movement_input.h"

#include <algorithm>

MovementInput::MovementInput():
        move_keys{
                {SDL_SCANCODE_W, {0.0f, -1.0f}}, {SDL_SCANCODE_UP, {0.0f, -1.0f}},
                {SDL_SCANCODE_S, {0.0f, 1.0f}},  {SDL_SCANCODE_DOWN, {0.0f, 1.0f}},
                {SDL_SCANCODE_A, {-1.0f, 0.0f}}, {SDL_SCANCODE_LEFT, {-1.0f, 0.0f}},
                {SDL_SCANCODE_D, {1.0f, 0.0f}},  {SDL_SCANCODE_RIGHT, {1.0f, 0.0f}},
        } {}

bool MovementInput::changed(MoveInput& out, bool enabled) {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    MoveInput current{0.0f, 0.0f};
    for (const auto& [key, direction]: move_keys) {
        if (enabled && keys[key]) {
            current.dir_x += direction.dir_x;
            current.dir_y += direction.dir_y;
        }
    }

    // envuelve el WASD y flechas en solo uno
    current.dir_x = std::clamp(current.dir_x, -1.0f, 1.0f);
    current.dir_y = std::clamp(current.dir_y, -1.0f, 1.0f);

    if (current.dir_x == last_sent.dir_x && current.dir_y == last_sent.dir_y) {
        return false;
    }
    last_sent = current;
    out = current;
    return true;
}
