#ifndef CLOCK_HUD_H
#define CLOCK_HUD_H

#include <cstdint>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../render/text_renderer.h"
#include "../sprites/sprite_catalog.h"

class ClockHud {
public:
    ClockHud(const SpriteCatalog& sprites, TextRenderer& text);

    // Dibuja reloj y dia con (x, y) como esquina superior izquierda
    void draw(SDL2pp::Renderer& renderer, int x, int y, uint16_t minute_of_day, uint8_t day) const;

    // Ancho del reloj en pantalla
    int width() const;
    // Alto del reloj en pantalla
    int height() const;

private:
    const SpriteCatalog& sprites;
    TextRenderer& text;

    std::string time_label(uint16_t minute_of_day) const;
    float day_progress(uint16_t minute_of_day) const;

    void draw_hand(SDL2pp::Renderer& renderer, int x, int y, float day_progress) const;
    void draw_centered(const std::string& label, const SDL2pp::Rect& band, int x, int y) const;
};

#endif  // CLOCK_HUD_H
