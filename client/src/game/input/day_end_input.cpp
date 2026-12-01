#include "day_end_input.h"

#include "sdl_event.h"

DayEndInput::DayEndInput(ClientNetwork& network, DayEndScreen& screen):
        network(network), screen(screen) {}

bool DayEndInput::captures_keyboard() const { return screen.is_visible(); }

bool DayEndInput::handle_event(const SDL_Event& event) {
    if (!screen.is_visible()) {
        return false;
    }

    const SdlEvent e(event);
    if (e.is_left_click() && screen.hit_ok(e.x(), e.y())) {
        screen.confirm();
        network.send_end_day_ok();
        return true;
    }

    return e.is_ui_input();
}
