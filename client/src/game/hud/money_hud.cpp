#include "money_hud.h"

#include <algorithm>
#include <string>

#include "../../constants.h"

namespace {
constexpr float SCALE = HUD_CLOCK_SCALE;

constexpr int SLOT_COUNT = 8;
constexpr int SLOT_FIRST_X = 17;
constexpr int SLOT_PITCH = 6;
constexpr int SLOT_Y = 4;
constexpr int SLOT_HEIGHT = 8;

constexpr uint32_t MAX_GOLD = 99999999;

constexpr SDL_Color TEXT_COLOR{60, 30, 10, 255};

int scaled(int value) { return static_cast<int>(value * SCALE); }
}  // namespace

MoneyHud::MoneyHud(const SpriteCatalog& sprites, TextRenderer& text):
        sprites(sprites), text(text) {}

void MoneyHud::draw(SDL2pp::Renderer& renderer, int x, int y, uint32_t gold) const {
    const Layer box = sprites.frame("hud_money_box");
    renderer.Copy(*box.texture, box.src, SDL2pp::Rect(x, y, scaled(box.src.w), scaled(box.src.h)));

    const std::string digits = std::to_string(std::min(gold, MAX_GOLD));
    const int first_slot = SLOT_COUNT - static_cast<int>(digits.size());

    for (size_t i = 0; i < digits.size(); ++i) {
        const std::string digit(1, digits[i]);
        const int slot = first_slot + static_cast<int>(i);
        const int slot_x = x + scaled(SLOT_FIRST_X + slot * SLOT_PITCH);
        const int text_x = slot_x + (scaled(SLOT_PITCH) - text.width_of(digit)) / 2;
        const int text_y = y + scaled(SLOT_Y) + (scaled(SLOT_HEIGHT) - text.height()) / 2;
        text.draw(digit, text_x, text_y, TEXT_COLOR);
    }
}
