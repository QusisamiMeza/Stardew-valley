#include "name_tag_painter.h"

namespace {
constexpr SDL_Color OWN_NAME_COLOR{255, 228, 161, 255};
constexpr SDL_Color OTHER_NAME_COLOR{255, 255, 255, 255};
constexpr SDL_Color SHADOW{0, 0, 0, 255};
}  // namespace

NameTagPainter::NameTagPainter(TextRenderer& text): text(text) {}

void NameTagPainter::draw(const std::string& name, const SDL2pp::Point& top_center,
                          bool is_local) const {
    if (name.empty()) {
        return;
    }

    const int x = top_center.x - text.width_of(name) / 2;
    text.draw(name, x + 1, top_center.y + 1, SHADOW);
    text.draw(name, x, top_center.y, is_local ? OWN_NAME_COLOR : OTHER_NAME_COLOR);
}
