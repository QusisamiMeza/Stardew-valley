#include "victory_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

VictoryInput::VictoryInput(VictoryScreen& screen): screen(screen) {}

bool VictoryInput::captures_keyboard() const { return screen.is_visible(); }

bool VictoryInput::handle_event(const SDL_Event& event) {
    if (!screen.is_visible()) {
        return false;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        if (screen.hit_continue(event.button.x, event.button.y)) {
            screen.hide();
            return true;
        }
        if (screen.hit_exit(event.button.x, event.button.y)) {
            SDL_Event quit{};
            quit.type = SDL_QUIT;
            SDL_PushEvent(&quit);
            return true;
        }
    }

    return SWALLOWED.count(event.type) > 0;
}
