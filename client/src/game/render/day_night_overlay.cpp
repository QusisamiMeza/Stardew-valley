#include "day_night_overlay.h"

#include <algorithm>
#include <unordered_set>

namespace {
// Desde DUSK_START oscurece de a poco hasta llegar al maximo en NIGHT_FULL.
// Entre medianoche y las 6:00 (fin del dia a las 2:00) queda al maximo.
constexpr int DUSK_START_MINUTE = 17 * 60;
constexpr int NIGHT_FULL_MINUTE = 22 * 60;
constexpr int DAWN_MINUTE = 6 * 60;

constexpr uint8_t MAX_ALPHA = 170;
constexpr SDL_Color NIGHT_COLOR{10, 10, 50, 255};

// Solo exteriores
const std::unordered_set<ZoneType> OUTDOOR_ZONES{ZoneType::FARM, ZoneType::TOWN};
}  // namespace

uint8_t DayNightOverlay::alpha_for(uint16_t minute_of_day) const {
    if (minute_of_day < DAWN_MINUTE) {
        return MAX_ALPHA;
    }
    const float t = static_cast<float>(minute_of_day - DUSK_START_MINUTE) /
                    (NIGHT_FULL_MINUTE - DUSK_START_MINUTE);
    return static_cast<uint8_t>(std::clamp(t, 0.0f, 1.0f) * MAX_ALPHA);
}

void DayNightOverlay::draw(SDL2pp::Renderer& renderer, uint16_t minute_of_day,
                           ZoneType zone) const {
    if (OUTDOOR_ZONES.count(zone) == 0) {
        return;
    }
    const uint8_t alpha = alpha_for(minute_of_day);
    if (alpha == 0) {
        return;
    }
    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(NIGHT_COLOR.r, NIGHT_COLOR.g, NIGHT_COLOR.b, alpha);
    renderer.FillRect(SDL2pp::Rect(SDL2pp::Point(0, 0), renderer.GetOutputSize()));
    renderer.SetDrawBlendMode(SDL_BLENDMODE_NONE);
}
