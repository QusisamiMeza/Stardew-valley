#include "day_end_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

DayEndInput::DayEndInput(ClientNetwork& network, DayEndScreen& screen):
        network(network), screen(screen) {}

bool DayEndInput::captures_keyboard() const { return screen.is_visible(); }

bool DayEndInput::handle_event(const SDL_Event& event) {
    if (!screen.is_visible()) {
        return false;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
        screen.hit_ok(event.button.x, event.button.y)) {
        screen.confirm();
        network.send_end_day_ok();
        return true;
    }

    return SWALLOWED.count(event.type) > 0;
}
