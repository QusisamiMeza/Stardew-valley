#ifndef SLOT_PICKER_H
#define SLOT_PICKER_H

#include <cstdint>
#include <optional>

#include <SDL2/SDL.h>

#include "../render/game_renderer.h"
#include "messages/inventory.h"

class SlotPicker {
public:
    SlotPicker(const GameRenderer& renderer, const Inventory& inventory);

    std::optional<uint8_t> pick(const SDL_Event& event) const;

private:
    const GameRenderer& renderer;
    const Inventory& inventory;
};

#endif  // SLOT_PICKER_H
