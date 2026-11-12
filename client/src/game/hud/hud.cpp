#include "hud.h"

namespace {
constexpr int MARGIN_PX = 20;
constexpr int GAP_PX = 10;

constexpr SDL_Color HEALTH_COLOR{200, 40, 40, 255};
constexpr SDL_Color HEALTH_LOW_COLOR{120, 10, 10, 255};
constexpr SDL_Color ENERGY_COLOR{60, 170, 60, 255};
constexpr SDL_Color ENERGY_LOW_COLOR{200, 140, 30, 255};


const SDL2pp::Rect HEALTH_HOLE(36, 176, 90, 607);
const SDL2pp::Rect ENERGY_HOLE(41, 187, 85, 734);
}  // namespace

Hud::Hud(const SpriteCatalog& sprites, TextRenderer& text):
        health(sprites, "hud_health_bar", HEALTH_HOLE),
        energy(sprites, "hud_energy_bar", ENERGY_HOLE),
        clock(sprites, text),
        money(sprites, text) {}

void Hud::draw(SDL2pp::Renderer& renderer, const PlayerSnapshot& player, uint16_t minute_of_day,
               uint8_t day) const {
    const SDL2pp::Point view = renderer.GetOutputSize();
    const int bottom = view.y - MARGIN_PX;
    const int energy_x = view.x - MARGIN_PX - energy.width();
    const int health_x = energy_x - GAP_PX - health.width();

    health.draw(renderer, health_x, bottom, player.health_percent, HEALTH_COLOR);
    energy.draw(renderer, energy_x, bottom, player.energy_percent, ENERGY_COLOR);
    const int clock_x = view.x - MARGIN_PX - clock.width();
    clock.draw(renderer, clock_x, MARGIN_PX, minute_of_day, day);
    money.draw(renderer, clock_x, MARGIN_PX + clock.height(), player.gold);
}
