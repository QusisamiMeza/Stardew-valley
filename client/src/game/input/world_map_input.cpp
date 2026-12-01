#include "world_map_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

WorldMapInput::WorldMapInput(WorldMapPanel& panel): panel(panel) {}

bool WorldMapInput::handle_event(const SDL_Event& event) {
    return panel.is_open() ? handle_open(event) : try_open(event);
}

bool WorldMapInput::captures_keyboard() const { return panel.is_open(); }

bool WorldMapInput::try_open(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT ||
        !panel.hit_button(event.button.x, event.button.y)) {
        return false;
    }
    panel.open();
    return true;
}

bool WorldMapInput::handle_open(const SDL_Event& event) {
    const bool left_click =
            event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT;
    const bool escape = event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE;
    if (escape || (left_click && panel.hit_close(event.button.x, event.button.y))) {
        panel.close();
        return true;
    }
    return SWALLOWED.count(event.type) > 0;
}
