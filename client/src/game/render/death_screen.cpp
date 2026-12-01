#include "death_screen.h"

namespace {
constexpr uint32_t DELAY_MS = 1500;  // deja ver la animación antes de oscurecer
constexpr int LINE_GAP = 12;
constexpr SDL_Color TEXT_COLOR{255, 228, 161, 255};
}  // namespace

DeathScreen::DeathScreen(TextRenderer& text): text(text) {}

void DeathScreen::update(bool is_fainted, bool is_day_ending, uint32_t now) {
    if (!is_fainted) {
        died_at.reset();
        visible = false;
        return;
    }
    if (!died_at) {
        died_at = now;
    }
    // si el dia esta terminando, manda la pantalla de fin de dia
    visible = !is_day_ending && now - *died_at >= DELAY_MS;
}

void DeathScreen::draw(SDL2pp::Renderer& renderer) {
    if (!visible) {
        return;
    }
    overlay.draw(renderer);

    const SDL2pp::Point view = renderer.GetOutputSize();
    const int line_h = text.height();
    const int top = view.y / 4;
    text.draw_centered("Estas muerto!", SDL2pp::Rect(0, top, view.x, line_h), TEXT_COLOR);
    text.draw_centered("Espera a que termine el dia para revivir",
                       SDL2pp::Rect(0, top + line_h + LINE_GAP, view.x, line_h), TEXT_COLOR);
}
