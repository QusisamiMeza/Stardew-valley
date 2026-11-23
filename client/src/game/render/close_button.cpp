#include "close_button.h"

#include "../../constants.h"

namespace {
constexpr int ICON_PX = 9;
constexpr int SIZE = ICON_PX * SPRITE_SCALE;
constexpr int MARGIN = 14;
}  // namespace

CloseButton::CloseButton(SDL2pp::Texture& icon): icon(icon) {}

void CloseButton::draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& panel) {
    area = SDL2pp::Rect(panel.x + panel.w - SIZE - MARGIN, panel.y + MARGIN, SIZE, SIZE);
    renderer.Copy(icon, SDL2pp::NullOpt, area);
}

void CloseButton::hide() { area = SDL2pp::Rect(); }

bool CloseButton::hit(int x, int y) const { return area.Contains(SDL2pp::Point(x, y)); }
