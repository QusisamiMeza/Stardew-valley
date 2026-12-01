#include "victory_screen.h"

#include <algorithm>
#include <string>

namespace {
constexpr float LOGO_MAX_W = 0.95f;
constexpr float LOGO_MAX_H = 0.75f;

constexpr int BUTTON_W = 240;
constexpr int BUTTON_H = 48;
constexpr int BUTTON_GAP = 24;
constexpr int LOGO_TO_BUTTONS = 16;

}  // namespace

VictoryScreen::VictoryScreen(SDL2pp::Texture& logo, SDL2pp::Texture& button_texture,
                             TextRenderer& text):
        logo(logo),
        continue_button(button_texture, text, "Seguir jugando"),
        exit_button(button_texture, text, "Salir del juego") {}

void VictoryScreen::show() { visible = true; }

void VictoryScreen::hide() { visible = false; }

bool VictoryScreen::is_visible() const { return visible; }

void VictoryScreen::draw(SDL2pp::Renderer& renderer) {
    if (!visible) {
        return;
    }
    const SDL2pp::Point view = renderer.GetOutputSize();

    overlay.draw(renderer);

    const SDL2pp::Point size = logo.GetSize();
    const float scale = std::min(view.x * LOGO_MAX_W / size.x, view.y * LOGO_MAX_H / size.y);
    const int w = static_cast<int>(size.x * scale);
    const int h = static_cast<int>(size.y * scale);

    const int block_h = h + LOGO_TO_BUTTONS + BUTTON_H;
    const int top = (view.y - block_h) / 2;
    renderer.Copy(logo, SDL2pp::NullOpt, SDL2pp::Rect((view.x - w) / 2, top, w, h));

    const int buttons_y = top + h + LOGO_TO_BUTTONS;
    const int left = (view.x - (2 * BUTTON_W + BUTTON_GAP)) / 2;
    continue_button.draw(renderer, SDL2pp::Rect(left, buttons_y, BUTTON_W, BUTTON_H));
    exit_button.draw(renderer,
                     SDL2pp::Rect(left + BUTTON_W + BUTTON_GAP, buttons_y, BUTTON_W, BUTTON_H));
}

bool VictoryScreen::hit_continue(int x, int y) const {
    return visible && continue_button.contains(x, y);
}

bool VictoryScreen::hit_exit(int x, int y) const { return visible && exit_button.contains(x, y); }
