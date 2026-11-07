#include "inventory_bar.h"

#include "../constants.h"

namespace {
constexpr int MARGIN_BOTTOM_PX = 10;
}  // namespace

InventoryBar::InventoryBar(const SpriteCatalog& sprites): sprites(sprites) {}

void InventoryBar::draw(SDL2pp::Renderer& renderer, const Inventory& inventory,
                        uint8_t selected_slot) const {
    const int slot_count = static_cast<int>(inventory.slots.size());
    const Layer slot = sprites.frame("slot");
    const Layer selected = sprites.frame("slot_selected");

    const int size = slot.src.w * SPRITE_SCALE;
    const SDL2pp::Point view = renderer.GetOutputSize();
    const int x0 = (view.x - slot_count * size) / 2;
    const int y = view.y - size - MARGIN_BOTTOM_PX;

    for (int i = 0; i < slot_count; ++i) {
        const SDL2pp::Rect dst(x0 + i * size, y, size, size);
        renderer.Copy(*slot.texture, slot.src, dst);
        if (i == selected_slot) {
            renderer.Copy(*selected.texture, selected.src, dst);
        }
    }
}
