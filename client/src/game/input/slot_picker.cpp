#include "slot_picker.h"

#include "../../constants.h"

#include "sdl_event.h"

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
    const SdlEvent e(event);
    if (e.is_left_click()) {
        return renderer.inventory_slot_at(inventory, e.x(), e.y());
    }
    return std::nullopt;
}
