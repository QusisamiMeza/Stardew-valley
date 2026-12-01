#ifndef SLOT_PAINTER_H
#define SLOT_PAINTER_H

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/sprite_catalog.h"
#include "messages/inventory.h"

#include "text_renderer.h"

class SlotPainter {
public:
    SlotPainter(const SpriteCatalog& sprites, TextRenderer& text);

    // Dibuja un casillero con su item y cantidad, shade oscurece el item
    void draw(SDL2pp::Renderer& renderer, const InventorySlot& content, const SDL2pp::Rect& dst,
              bool is_selected = false, Uint8 shade = 255) const;

private:
    const SpriteCatalog& sprites;
    TextRenderer& text;
};

#endif  // SLOT_PAINTER_H
