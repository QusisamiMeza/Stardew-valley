#include "victory_input.h"

#include "sdl_event.h"

VictoryInput::VictoryInput(VictoryScreen& screen): screen(screen) {}

bool VictoryInput::captures_keyboard() const { return screen.is_visible(); }

bool VictoryInput::handle_event(const SDL_Event& event) {
    if (!screen.is_visible()) {
        return false;
    }

    const SdlEvent e(event);
    if (e.is_left_click()) {
        if (screen.hit_continue(e.x(), e.y())) {
            screen.hide();
            return true;
        }
        if (screen.hit_exit(e.x(), e.y())) {
            SdlEvent::request_quit();
            return true;
        }
    }

    return e.is_ui_input();
}
