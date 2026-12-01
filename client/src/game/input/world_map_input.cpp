#include "world_map_input.h"

#include "sdl_event.h"

WorldMapInput::WorldMapInput(WorldMapPanel& panel): panel(panel) {}

bool WorldMapInput::handle_event(const SDL_Event& event) {
    return panel.is_open() ? handle_open(event) : try_open(event);
}

bool WorldMapInput::captures_keyboard() const { return panel.is_open(); }

bool WorldMapInput::try_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click() || !panel.hit_button(e.x(), e.y())) {
        return false;
    }
    panel.open();
    return true;
}

bool WorldMapInput::handle_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (e.is_key_down(SDLK_ESCAPE) || (e.is_left_click() && panel.hit_close(e.x(), e.y()))) {
        panel.close();
        return true;
    }
    return e.is_ui_input();
}
