#ifndef STAT_BAR_H
#define STAT_BAR_H

#include <cstdint>
#include <string>

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/sprite_catalog.h"

class StatBar {
public:
    StatBar(const SpriteCatalog& sprites, std::string sprite_id, SDL2pp::Rect hole);

    // Dibuja la barra llena al percent con su base en bottom
    void draw(SDL2pp::Renderer& renderer, int x, int bottom, uint8_t percent, SDL_Color fill) const;

    // Ancho de la barra en pantalla
    int width() const;

private:
    const SpriteCatalog& sprites;
    std::string sprite_id;
    SDL2pp::Rect hole;
};

#endif  // STAT_BAR_H
