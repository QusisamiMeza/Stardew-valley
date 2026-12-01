#include "inventory_bar.h"

#include <unordered_set>

#include "../../constants.h"

namespace {
constexpr int MARGIN_BOTTOM_PX = 20;
constexpr Uint8 DIMMED = 90;
constexpr Uint8 NORMAL = 255;

const std::unordered_set<ItemType> NOT_GIFTABLE{
        ItemType::NONE, ItemType::PICKAXE, ItemType::WATERING_CAN, ItemType::HOE, ItemType::SWORD};
}  // namespace

InventoryBar::InventoryBar(const SlotPainter& slot_painter): slot_painter(slot_painter) {}

void InventoryBar::draw(SDL2pp::Renderer& renderer, const Inventory& inventory,
                        bool gift_mode) const {
    const int slot_count = static_cast<int>(inventory.slots.size());
    const SDL2pp::Point view = renderer.GetOutputSize();

    for (int i = 0; i < slot_count; ++i) {
        const InventorySlot& content = inventory.slots[i];
        const bool dimmed = gift_mode && NOT_GIFTABLE.count(content.type) > 0;
        slot_painter.draw(renderer, content, slot_rect(view, slot_count, i),
                          i == inventory.equipped_slot, dimmed ? DIMMED : NORMAL);
    }
}

SDL2pp::Rect InventoryBar::slot_rect(const SDL2pp::Point& view, int slot_count, int index) const {
    const int x0 = (view.x - slot_count * TILE_SCREEN_PX) / 2;
    const int y = view.y - TILE_SCREEN_PX - MARGIN_BOTTOM_PX;
    return SDL2pp::Rect(x0 + index * TILE_SCREEN_PX, y, TILE_SCREEN_PX, TILE_SCREEN_PX);
}

std::optional<uint8_t> InventoryBar::slot_at(const SDL2pp::Point& view, int slot_count, int x,
                                             int y) const {
    for (int i = 0; i < slot_count; ++i) {
        if (slot_rect(view, slot_count, i).Contains(SDL2pp::Point(x, y))) {
            return static_cast<uint8_t>(i);
        }
    }
    return std::nullopt;
}
