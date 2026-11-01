#include "game_input_handler.h"

#include <algorithm>
#include <utility>

GameInputHandler::GameInputHandler():
        move_keys{
                {SDL_SCANCODE_W, {0.0f, -1.0f}}, {SDL_SCANCODE_UP, {0.0f, -1.0f}},
                {SDL_SCANCODE_S, {0.0f, 1.0f}},  {SDL_SCANCODE_DOWN, {0.0f, 1.0f}},
                {SDL_SCANCODE_A, {-1.0f, 0.0f}}, {SDL_SCANCODE_LEFT, {-1.0f, 0.0f}},
                {SDL_SCANCODE_D, {1.0f, 0.0f}},  {SDL_SCANCODE_RIGHT, {1.0f, 0.0f}},
        } {}

// provisional, capaz se puede hardcodear aca las func(?)
void GameInputHandler::bind_action(SDL_Keycode key, std::function<void()> action) {
    action_keys[key] = std::move(action);
}

void GameInputHandler::bind_mouse_action(Uint8 button, std::function<void()> action) {
    mouse_actions[button] = std::move(action);
}

void GameInputHandler::handle_event(const SDL_Event& event) {
    if (event.type == SDL_MOUSEBUTTONDOWN) {
        auto it = mouse_actions.find(event.button.button);
        if (it != mouse_actions.end()) {
            it->second();
        }
        return;
    }

    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return;
    }

    auto it = action_keys.find(event.key.keysym.sym);
    if (it != action_keys.end()) {
        it->second();
    }
}

bool GameInputHandler::move_changed(MoveInput& out) {
    const Uint8* keys = SDL_GetKeyboardState(nullptr);

    MoveInput current{0.0f, 0.0f};
    for (const auto& [key, direction]: move_keys) {
        if (keys[key]) {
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
