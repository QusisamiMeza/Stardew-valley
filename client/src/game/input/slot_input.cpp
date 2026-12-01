#include "slot_input.h"

#include <cstdint>

#include "action_factory.h"

SlotInput::SlotInput(ClientNetwork& network, const GameRenderer& renderer,
                     const Inventory& inventory):
        network(network), picker(renderer, inventory) {}

bool SlotInput::handle_event(const SDL_Event& event) {
    const std::optional<uint8_t> slot = picker.pick(event);
    if (!slot) {
        return false;
    }
    network.send_action(ActionFactory::select_slot(*slot));
    return true;
}
