#ifndef INVENTORY_BAR_H
#define INVENTORY_BAR_H

#include <cstdint>

#include <SDL2pp/SDL2pp.hh>

#include "messages/inventory.h"

#include "sprite_catalog.h"

class InventoryBar {
public:
    explicit InventoryBar(const SpriteCatalog& sprites);

    void draw(SDL2pp::Renderer& renderer, const Inventory& inventory, uint8_t selected_slot) const;

private:
    const SpriteCatalog& sprites;
};

#endif  // INVENTORY_BAR_H
