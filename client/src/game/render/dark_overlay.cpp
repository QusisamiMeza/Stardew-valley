#include "dark_overlay.h"

namespace {
constexpr uint8_t DARKEN_ALPHA = 180;
}  // namespace

void DarkOverlay::draw(SDL2pp::Renderer& renderer) const {
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(0, 0, 0, DARKEN_ALPHA);
    renderer.FillRect(SDL2pp::Rect(SDL2pp::Point(0, 0), renderer.GetOutputSize()));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
