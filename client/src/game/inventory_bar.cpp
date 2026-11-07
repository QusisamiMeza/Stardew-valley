#include "inventory_bar.h"

#include <string>
#include <unordered_map>

#include "../constants.h"

namespace {
constexpr int MARGIN_BOTTOM_PX = 20;
constexpr int ICON_SCALE = 2;
constexpr int SLOT_ART_PX = 15;

const std::unordered_map<ItemType, std::string> ITEM_ICON{
        {ItemType::HOE, "icon_hoe"},
        {ItemType::PICKAXE, "icon_pickaxe"},
        {ItemType::WATERING_CAN, "icon_watering_can"},
};

}  // namespace

InventoryBar::InventoryBar(const SpriteCatalog& sprites): sprites(sprites) {}

void InventoryBar::draw(SDL2pp::Renderer& renderer, const Inventory& inventory) const {
    const int slot_count = static_cast<int>(inventory.slots.size());
    const Layer slot = sprites.frame("slot");
    const Layer selected = sprites.frame("slot_selected");

    const int size = slot.src.w * SPRITE_SCALE;
    const SDL2pp::Point view = renderer.GetOutputSize();
    const int x0 = (view.x - slot_count * size) / 2;
    const int y = view.y - size - MARGIN_BOTTOM_PX;

    for (int i = 0; i < slot_count; ++i) {
        const SDL2pp::Rect dst(x0 + i * size, y, size, size);
        const Layer& sprite = (i == inventory.equipped_slot) ? selected : slot;
        renderer.Copy(*sprite.texture, sprite.src, dst);

        const auto icon_id = ITEM_ICON.find(inventory.slots[i].type);
        if (icon_id != ITEM_ICON.end()) {
            const Layer icon = sprites.frame(icon_id->second);
            const int icon_size = icon.src.w * ICON_SCALE;
            const int pad = (SLOT_ART_PX * SPRITE_SCALE - icon_size) / 2;
            const SDL2pp::Rect icon_dst(dst.x + pad, dst.y + pad, icon_size, icon_size);
            renderer.Copy(*icon.texture, icon.src, icon_dst);
        }
    }
}
