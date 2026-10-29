#ifndef GAME_INPUT_HANDLER_H
#define GAME_INPUT_HANDLER_H

#include <functional>
#include <map>

#include <SDL2/SDL.h>

#include "messages/move_input.h"

class GameInputHandler {
public:
    GameInputHandler();

    void bind_action(SDL_Keycode key, std::function<void()> action);

    void bind_mouse_action(Uint8 button, std::function<void()> action);

    void handle_event(const SDL_Event& event);  // esta func y bind son para proximos handlers

    bool move_changed(MoveInput& out);

private:
    std::map<SDL_Scancode, MoveInput> move_keys;
    std::map<SDL_Keycode, std::function<void()>> action_keys;
    std::map<Uint8, std::function<void()>> mouse_actions;
    MoveInput last_sent{0.0f, 0.0f};
};

#endif
