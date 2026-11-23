#include "victory_screen.h"

#include <algorithm>
#include <string>

namespace {
constexpr uint8_t DARKEN_ALPHA = 180;
constexpr float LOGO_MAX_W = 0.95f;
constexpr float LOGO_MAX_H = 0.75f;

constexpr int BUTTON_W = 240;
constexpr int BUTTON_H = 48;
constexpr int BUTTON_GAP = 24;
constexpr int LOGO_TO_BUTTONS = 16;

constexpr int SLOT_CORNER = 1;
constexpr int SLOT_STRETCH = 14;
constexpr int SLOT_SCALE = 3;
constexpr SDL_Color SLOT_LIGHT{255, 228, 161, 255};

bool contains(const SDL2pp::Rect& r, int x, int y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}
}  // namespace

VictoryScreen::VictoryScreen(SDL2pp::Texture& logo, SDL2pp::Texture& button_texture,
                             TextRenderer& text):
        logo(logo),
        button_frame(button_texture, SLOT_CORNER, SLOT_STRETCH, SLOT_SCALE),
        text(text) {}

void VictoryScreen::show() { visible = true; }

void VictoryScreen::hide() { visible = false; }

bool VictoryScreen::is_visible() const { return visible; }

void VictoryScreen::draw(SDL2pp::Renderer& renderer) {
    if (!visible) {
        return;
    }
    const SDL2pp::Point view = renderer.GetOutputSize();

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, DARKEN_ALPHA);
    renderer.FillRect(SDL2pp::Rect(SDL2pp::Point(0, 0), view));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);

    const SDL2pp::Point size = logo.GetSize();
    const float scale = std::min(view.x * LOGO_MAX_W / size.x, view.y * LOGO_MAX_H / size.y);
    const int w = static_cast<int>(size.x * scale);
    const int h = static_cast<int>(size.y * scale);

    const int block_h = h + LOGO_TO_BUTTONS + BUTTON_H;
    const int top = (view.y - block_h) / 2;
    renderer.Copy(logo, SDL2pp::NullOpt, SDL2pp::Rect((view.x - w) / 2, top, w, h));

    const int buttons_y = top + h + LOGO_TO_BUTTONS;
    const int left = (view.x - (2 * BUTTON_W + BUTTON_GAP)) / 2;
    continue_button = SDL2pp::Rect(left, buttons_y, BUTTON_W, BUTTON_H);
    exit_button = SDL2pp::Rect(left + BUTTON_W + BUTTON_GAP, buttons_y, BUTTON_W, BUTTON_H);
    draw_button(renderer, continue_button, "Seguir jugando");
    draw_button(renderer, exit_button, "Salir del juego");
}

void VictoryScreen::draw_button(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area,
                                const std::string& label) {
    button_frame.draw(renderer, area);
    text.draw(label, area.x + (area.w - text.width_of(label)) / 2,
              area.y + (area.h - text.height()) / 2, SLOT_LIGHT);
}

bool VictoryScreen::hit_continue(int x, int y) const {
    return visible && contains(continue_button, x, y);
}

bool VictoryScreen::hit_exit(int x, int y) const { return visible && contains(exit_button, x, y); }
