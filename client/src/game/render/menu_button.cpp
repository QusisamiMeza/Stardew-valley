#include "menu_button.h"

#include <string>

MenuButton::MenuButton(SDL2pp::Texture& texture, TextRenderer& text, const std::string& label,
                       SDL_Color label_color):
        frame(texture, style::SLOT_CORNER, style::SLOT_STRETCH, style::SLOT_SCALE),
        text(text),
        label(label),
        label_color(label_color) {}

void MenuButton::draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& new_area) {
    area = new_area;
    frame.draw(renderer, area);
    text.draw_centered(label, area, label_color);
}

bool MenuButton::contains(int x, int y) const { return area.Contains(x, y); }

void MenuButton::set_label(const std::string& new_label) { label = new_label; }

void MenuButton::hide() { area = SDL2pp::Rect(); }
