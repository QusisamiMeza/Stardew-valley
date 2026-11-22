#include "slot_input.h"

#include <cstdint>


SlotInput::SlotInput(ClientNetwork& network, const GameRenderer& renderer,
                     const Inventory& inventory):
        network(network), picker(renderer, inventory) {}

bool SlotInput::handle_event(const SDL_Event& event) {
    const std::optional<uint8_t> slot = picker.pick(event);
    if (!slot) {
        return false;
    }
    network.send_action(Action{.type = ActionType::SELECT_SLOT,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = 0,
                               .item_slot = *slot});
    return true;
}
