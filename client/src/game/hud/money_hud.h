#ifndef MONEY_HUD_H
#define MONEY_HUD_H

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "../render/text_renderer.h"
#include "../sprites/sprite_catalog.h"

class MoneyHud {
public:
    MoneyHud(const SpriteCatalog& sprites, TextRenderer& text);

    // Dibuja el oro con (x, y) como esquina superior izquierda
    void draw(SDL2pp::Renderer& renderer, int x, int y, uint32_t gold) const;

private:
    const SpriteCatalog& sprites;
    TextRenderer& text;
};

#endif  // MONEY_HUD_H
