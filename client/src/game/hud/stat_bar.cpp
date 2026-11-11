#include "stat_bar.h"

#include <algorithm>
#include <utility>

#include "../../constants.h"

StatBar::StatBar(const SpriteCatalog& sprites, std::string sprite_id, SDL2pp::Rect hole):
        sprites(sprites), sprite_id(std::move(sprite_id)), hole(hole) {}

int StatBar::width() const {
    return static_cast<int>(sprites.frame(sprite_id).src.w * HUD_BAR_SCALE);
}

void StatBar::draw(SDL2pp::Renderer& renderer, int x, int bottom, uint8_t percent,
                   SDL_Color fill) const {
    const Layer frame = sprites.frame(sprite_id);
    const int w = static_cast<int>(frame.src.w * HUD_BAR_SCALE);
    const int h = static_cast<int>(frame.src.h * HUD_BAR_SCALE);
    const int y = bottom - h;
    renderer.Copy(*frame.texture, frame.src, SDL2pp::Rect(x, y, w, h));

    const int hole_x = x + static_cast<int>(hole.x * HUD_BAR_SCALE);
    const int hole_y = y + static_cast<int>(hole.y * HUD_BAR_SCALE);
    const int hole_w = static_cast<int>(hole.w * HUD_BAR_SCALE);
    const int hole_h = static_cast<int>(hole.h * HUD_BAR_SCALE);

    const int fill_h = hole_h * std::min<int>(percent, 100) / 100;
    renderer.SetDrawColor(fill.r, fill.g, fill.b, 255);
    renderer.FillRect(SDL2pp::Rect(hole_x, hole_y + hole_h - fill_h, hole_w, fill_h));
}
