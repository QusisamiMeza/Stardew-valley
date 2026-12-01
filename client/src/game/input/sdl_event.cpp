#include "sdl_event.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> UI_INPUT_TYPES = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                                   SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

SdlEvent::SdlEvent(const SDL_Event& event): event(event) {}

bool SdlEvent::is_left_click() const {
    return event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT;
}

bool SdlEvent::is_key_down(SDL_Keycode key) const {
    return event.type == SDL_KEYDOWN && event.key.keysym.sym == key;
}

bool SdlEvent::is_key_press(SDL_Keycode key) const { return is_key_down(key) && !event.key.repeat; }

bool SdlEvent::is_ui_input() const { return UI_INPUT_TYPES.count(event.type) > 0; }

int SdlEvent::x() const { return event.button.x; }

int SdlEvent::y() const { return event.button.y; }

void SdlEvent::request_quit() {
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
}
