#include "clock_hud.h"

#include <algorithm>
#include <cstdio>

#include "../../constants.h"

namespace {

// Mismos valores que game_clock.h del servidor. HACER UN CONST COMPARTIDO PARA NO REPETIR!!
constexpr int DAY_START_MINUTE = 6 * 60;
constexpr int DAY_LENGTH_MINUTES = 20 * 60;
constexpr int MINUTES_PER_DAY = 24 * 60;

// Franjas del cuerpo donde va el texto (coordenadas del PNG).
const SDL2pp::Rect DAY_BAND(27, 4, 40, 7);
const SDL2pp::Rect TIME_BAND(27, 27, 40, 8);

// Centro del dial y punto de giro de la aguja dentro de su sprite.
constexpr int DIAL_CENTER_X = 22;
constexpr int DIAL_CENTER_Y = 20;
constexpr int HAND_PIVOT_X = 3;
constexpr int HAND_PIVOT_Y = 17;

// A las 6:00 la aguja apunta hacia abajo (180) y a las 2:00 hacia arriba (360),
// pasando por la izquierda, que es donde esta el semicirculo.
constexpr double HAND_START_DEG = 180.0;
constexpr double HAND_SWEEP_DEG = 180.0;

constexpr SDL_Color TEXT_COLOR{60, 30, 10, 255};

int scaled(int value) { return static_cast<int>(value * HUD_CLOCK_SCALE); }
}  // namespace

ClockHud::ClockHud(const SpriteCatalog& sprites, TextRenderer& text):
        sprites(sprites), text(text) {}

int ClockHud::width() const { return scaled(sprites.frame("hud_clock_body").src.w); }

int ClockHud::height() const { return scaled(sprites.frame("hud_clock_body").src.h); }

std::string ClockHud::time_label(uint16_t minute_of_day) const {
    const int hour = minute_of_day / 60;
    const int minute = minute_of_day % 60;
    const int hour_12 = (hour % 12 == 0) ? 12 : hour % 12;
    const char* suffix = (hour >= 12) ? "pm" : "am";

    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d %s", hour_12, minute, suffix);
    return buffer;
}

float ClockHud::day_progress(uint16_t minute_of_day) const {
    const int elapsed = (minute_of_day + MINUTES_PER_DAY - DAY_START_MINUTE) % MINUTES_PER_DAY;
    return static_cast<float>(std::min(elapsed, DAY_LENGTH_MINUTES)) / DAY_LENGTH_MINUTES;
}

void ClockHud::draw(SDL2pp::Renderer& renderer, int x, int y, uint16_t minute_of_day,
                    uint8_t day) const {
    const Layer body = sprites.frame("hud_clock_body");
    renderer.Copy(*body.texture, body.src,
                  SDL2pp::Rect(x, y, scaled(body.src.w), scaled(body.src.h)));

    draw_hand(renderer, x, y, day_progress(minute_of_day));
    draw_centered("Dia " + std::to_string(day), DAY_BAND, x, y);
    draw_centered(time_label(minute_of_day), TIME_BAND, x, y);
}

void ClockHud::draw_hand(SDL2pp::Renderer& renderer, int x, int y, float day_progress) const {
    const Layer hand = sprites.frame("hud_clock_hand");

    const SDL2pp::Point pivot(scaled(HAND_PIVOT_X) + scaled(1) / 2,
                              scaled(HAND_PIVOT_Y) + scaled(1) / 2);

    const SDL2pp::Rect dst(x + scaled(DIAL_CENTER_X) - pivot.x, y + scaled(DIAL_CENTER_Y) - pivot.y,
                           scaled(hand.src.w), scaled(hand.src.h));

    const double angle = HAND_START_DEG + HAND_SWEEP_DEG * day_progress;
    renderer.Copy(*hand.texture, hand.src, dst, angle, pivot);
}

void ClockHud::draw_centered(const std::string& label, const SDL2pp::Rect& band, int x,
                             int y) const {
    const int band_x = x + scaled(band.x);
    const int band_y = y + scaled(band.y);
    const int text_x = band_x + (scaled(band.w) - text.width_of(label)) / 2;
    const int text_y = band_y + (scaled(band.h) - text.height()) / 2;
    text.draw(label, text_x, text_y, TEXT_COLOR);
}
