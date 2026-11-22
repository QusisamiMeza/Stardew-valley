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
    std::optional<uint8_t> slot_at(const SDL2pp::Point& view, int slot_count, int x, int y) const;

private:
    const SpriteCatalog& sprites;

    SDL2pp::Rect slot_rect(const SDL2pp::Point& view, int slot_count, int index) const;
};

#endif  // INVENTORY_BAR_H
