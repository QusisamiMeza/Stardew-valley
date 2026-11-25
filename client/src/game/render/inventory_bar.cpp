#include "inventory_bar.h"

#include <algorithm>
#include <array>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "../../constants.h"

namespace {
constexpr int MARGIN_BOTTOM_PX = 20;
constexpr int ICON_SCALE = 2;
constexpr int SLOT_ART_PX = 15;
constexpr SDL_Color TEXT_COLOR{85, 45, 15, 255};
constexpr int TEXT_PAD_PX = 3;

constexpr Uint8 DIMMED = 90;
constexpr Uint8 NORMAL = 255;

const std::unordered_set<ItemType> NOT_GIFTABLE{
        ItemType::NONE, ItemType::PICKAXE, ItemType::WATERING_CAN, ItemType::HOE, ItemType::SWORD};

void copy_shaded(SDL2pp::Renderer& renderer, const Layer& layer, const SDL2pp::Rect& dst,
                 Uint8 shade) {
    layer.texture->SetColorMod(shade, shade, shade);
    renderer.Copy(*layer.texture, layer.src, dst);
    layer.texture->SetColorMod(NORMAL, NORMAL, NORMAL);
}

const std::unordered_map<ItemType, std::string> ITEM_ICON{
        {ItemType::HOE, "icon_hoe"},
        {ItemType::PICKAXE, "icon_pickaxe"},
        {ItemType::WATERING_CAN, "icon_watering_can"},
        {ItemType::SWORD, "icon_sword"},
        {ItemType::STRAWBERRY_SEED, "strawberry_seed"},
        {ItemType::GREEN_ONION_SEED, "green_onion_seed"},
        {ItemType::POTATO_SEED, "potato_seed"},
        {ItemType::PUMPKIN_SEED, "pumpkin_seed"},
        {ItemType::COAL, "mineral_coal"},
        {ItemType::LAPIS, "mineral_lapis"},
        {ItemType::SILVER, "mineral_silver"},
        {ItemType::GOLD, "mineral_gold"},
        {ItemType::MILK, "product_milk"},
        {ItemType::EGG, "product_egg"},
        {ItemType::CHEST, "item_chest"},
        {ItemType::FURNITURE_TABLE, "furniture_table"},
        {ItemType::FURNITURE_CHAIR, "furniture_chair"},
        {ItemType::FURNITURE_LAMP, "furniture_lamp"},
        {ItemType::FURNITURE_RUG, "furniture_rug"},
        {ItemType::FURNITURE_PLANT, "furniture_plant"},
        {ItemType::FURNITURE_PAINTING, "furniture_painting"},
        {ItemType::FURNITURE_VASE, "furniture_vase"},
        {ItemType::FURNITURE_BOX, "furniture_box"},
        {ItemType::FURNITURE_SIGN, "furniture_sign"},
        {ItemType::FURNITURE_SMALL_BENCH, "furniture_bench"},
        {ItemType::FURNITURE_DECORATION, "furniture_deco"},
        {ItemType::FURNITURE_SHRUB, "furniture_shrub"},
        {ItemType::FURNITURE_STATUE, "furniture_statue"},
};

const std::unordered_map<ItemType, std::string> PRODUCT_NAME{
        {ItemType::STRAWBERRY, "strawberry"},
        {ItemType::GREEN_ONION, "green_onion"},
        {ItemType::POTATO, "potato"},
        {ItemType::PUMPKIN, "pumpkin"},
};

const std::array<std::string, 5> QUALITY_NAME = {"base", "good", "excellent", "incredible",
                                                 "perfect"};

std::string icon_id_of(const InventorySlot& slot) {
    const auto icon = ITEM_ICON.find(slot.type);
    if (icon != ITEM_ICON.end()) {
        return icon->second;
    }
    const auto product = PRODUCT_NAME.find(slot.type);
    if (product != PRODUCT_NAME.end()) {
        const size_t quality = std::min<size_t>(slot.quality, QUALITY_NAME.size() - 1);
        return product->second + "_" + QUALITY_NAME[quality];
    }
    return "";
}

}  // namespace

InventoryBar::InventoryBar(const SpriteCatalog& sprites, TextRenderer& text):
        sprites(sprites), text(text) {}

void InventoryBar::draw(SDL2pp::Renderer& renderer, const Inventory& inventory,
                        bool gift_mode) const {
    const int slot_count = static_cast<int>(inventory.slots.size());
    const Layer slot = sprites.frame("slot");
    const Layer selected = sprites.frame("slot_selected");

    const SDL2pp::Point view = renderer.GetOutputSize();

    for (int i = 0; i < slot_count; ++i) {
        const SDL2pp::Rect dst = slot_rect(view, slot_count, i);
        const bool dimmed = gift_mode && NOT_GIFTABLE.count(inventory.slots[i].type) > 0;
        const Uint8 shade = dimmed ? DIMMED : NORMAL;

        const Layer& sprite = (i == inventory.equipped_slot) ? selected : slot;
        copy_shaded(renderer, sprite, dst, shade);

        const std::string icon_id = icon_id_of(inventory.slots[i]);
        if (!icon_id.empty()) {
            const Layer icon = sprites.frame(icon_id);
            const int art = SLOT_ART_PX * SPRITE_SCALE;
            // los sprites más altos que un tile se achican para entrar en el slot
            const int longest_side = std::max({icon.src.w, icon.src.h, TILE_SIZE});
            const int icon_w = icon.src.w * ICON_SCALE * TILE_SIZE / longest_side;
            const int icon_h = icon.src.h * ICON_SCALE * TILE_SIZE / longest_side;
            const SDL2pp::Rect icon_dst(dst.x + (art - icon_w) / 2, dst.y + (art - icon_h) / 2,
                                        icon_w, icon_h);
            copy_shaded(renderer, icon, icon_dst, shade);
        }

        const uint8_t quantity = inventory.slots[i].quantity;
        if (quantity > 1) {
            const std::string label = std::to_string(quantity);
            const int art = SLOT_ART_PX * SPRITE_SCALE;
            const int tx = dst.x + art - text.width_of(label) - TEXT_PAD_PX;
            const int ty = dst.y + art - text.height() - TEXT_PAD_PX;
            text.draw(label, tx, ty, TEXT_COLOR);
        }
    }
}

SDL2pp::Rect InventoryBar::slot_rect(const SDL2pp::Point& view, int slot_count, int index) const {
    const int size = sprites.frame("slot").src.w * SPRITE_SCALE;
    const int x0 = (view.x - slot_count * size) / 2;
    const int y = view.y - size - MARGIN_BOTTOM_PX;
    return SDL2pp::Rect(x0 + index * size, y, size, size);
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
