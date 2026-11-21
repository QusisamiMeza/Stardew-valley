#ifndef INVENTORY_BAR_H
#define INVENTORY_BAR_H

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "../sprites/sprite_catalog.h"
#include "messages/inventory.h"

#include "text_renderer.h"

class InventoryBar {
public:
    explicit InventoryBar(const SpriteCatalog& sprites, TextRenderer& text);
    TextRenderer& text;

    void draw(SDL2pp::Renderer& renderer, const Inventory& inventory, bool gift_mode) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // INVENTORY_BAR_H
