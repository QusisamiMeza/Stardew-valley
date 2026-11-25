#include "menu_button.h"

#include <string>

namespace {
constexpr int SLOT_CORNER = 1;
constexpr int SLOT_STRETCH = 14;
constexpr int SLOT_SCALE = 3;
constexpr SDL_Color LABEL_COLOR{255, 228, 161, 255};
}  // namespace

MenuButton::MenuButton(SDL2pp::Texture& texture, TextRenderer& text, const std::string& label):
        frame(texture, SLOT_CORNER, SLOT_STRETCH, SLOT_SCALE), text(text), label(label) {}

void MenuButton::draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& new_area) {
    area = new_area;
    frame.draw(renderer, area);
    text.draw_centered(label, area, LABEL_COLOR);
}

bool MenuButton::contains(int x, int y) const { return area.Contains(x, y); }
