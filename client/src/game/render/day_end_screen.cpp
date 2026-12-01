#include "day_end_screen.h"

#include <string>

namespace {
constexpr int BUTTON_W = 160;
constexpr int BUTTON_H = 48;
constexpr int TITLE_TO_BUTTON = 24;
constexpr SDL_Color TEXT_COLOR{255, 228, 161, 255};
}  // namespace

DayEndScreen::DayEndScreen(SDL2pp::Texture& button_texture, TextRenderer& text):
        ok_button(button_texture, text, "OK"), text(text) {}

void DayEndScreen::update(bool is_day_ending, uint8_t current_day) {
    visible = is_day_ending;
    day = current_day;
    if (!visible) {
        confirmed = false;
    }
}

void DayEndScreen::confirm() { confirmed = true; }

bool DayEndScreen::is_visible() const { return visible; }

bool DayEndScreen::hit_ok(int x, int y) const {
    return visible && !confirmed && ok_button.contains(x, y);
}

void DayEndScreen::draw(SDL2pp::Renderer& renderer) {
    if (!visible) {
        return;
    }
    overlay.draw(renderer);

    const SDL2pp::Point view = renderer.GetOutputSize();
    const int title_h = text.height();
    const int top = (view.y - (title_h + TITLE_TO_BUTTON + BUTTON_H)) / 2;
    text.draw_centered("Dia " + std::to_string(day) + " terminado",
                       SDL2pp::Rect(0, top, view.x, title_h), TEXT_COLOR);

    const SDL2pp::Rect button_area((view.x - BUTTON_W) / 2, top + title_h + TITLE_TO_BUTTON,
                                   BUTTON_W, BUTTON_H);
    if (confirmed) {
        text.draw_centered("Esperando a los demas jugadores...", button_area, TEXT_COLOR);
    } else {
        ok_button.draw(renderer, button_area);
    }
}
