#include "slot_picker.h"

#include "../../constants.h"

SlotPicker::SlotPicker(const GameRenderer& renderer, const Inventory& inventory):
        renderer(renderer), inventory(inventory) {}

std::optional<uint8_t> SlotPicker::pick(const SDL_Event& event) const {
    if (event.type == SDL_KEYDOWN && !event.key.repeat) {
        const SDL_Keycode key = event.key.keysym.sym;
        if (key >= SDLK_1 && key < SDLK_1 + INVENTORY_SLOTS) {
            return static_cast<uint8_t>(key - SDLK_1);
        }
        return std::nullopt;
    }
    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        return renderer.inventory_slot_at(inventory, event.button.x, event.button.y);
    }
    return std::nullopt;
}
