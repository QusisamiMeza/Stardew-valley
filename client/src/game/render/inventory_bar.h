#ifndef INVENTORY_BAR_H
#define INVENTORY_BAR_H

#include <cstdint>
#include <optional>

#include <SDL2pp/SDL2pp.hh>

#include "messages/inventory.h"

#include "slot_painter.h"

class InventoryBar {
public:
    explicit InventoryBar(const SlotPainter& slot_painter);

    // Dibuja la barra, en modo regalo oscurece lo que no se puede regalar
    void draw(SDL2pp::Renderer& renderer, const Inventory& inventory, bool gift_mode) const;
    // Casillero bajo (x, y), nullopt si no hay
    std::optional<uint8_t> slot_at(const SDL2pp::Point& view, int slot_count, int x, int y) const;

private:
    const SlotPainter& slot_painter;

    SDL2pp::Rect slot_rect(const SDL2pp::Point& view, int slot_count, int index) const;
};

#endif  // INVENTORY_BAR_H
