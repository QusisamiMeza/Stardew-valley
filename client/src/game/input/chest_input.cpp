#include "chest_input.h"

#include "action_factory.h"
#include "sdl_event.h"

ChestInput::ChestInput(ClientNetwork& network, const GameRenderer& renderer,
                       const WorldSnapshot& snapshot, const Inventory& inventory,
                       ChestPanel& panel):
        network(network),
        renderer(renderer),
        snapshot(snapshot),
        panel(panel),
        picker(renderer, inventory) {}

bool ChestInput::handle_event(const SDL_Event& event) {
    return panel.is_open() ? handle_open(event) : try_open(event);
}

bool ChestInput::captures_keyboard() const { return panel.is_open(); }

bool ChestInput::try_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click()) {
        return false;
    }

    const WorldPoint target = renderer.get_camera().screen_to_world(e.x(), e.y());
    if (!renderer.is_chest_at(snapshot, target)) {
        return false;
    }

    network.send_action(ActionFactory::interact(target));
    return true;
}

bool ChestInput::handle_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (e.is_key_down(SDLK_ESCAPE) || (e.is_left_click() && panel.hit_close(e.x(), e.y()))) {
        panel.close();
        return true;
    }

    if (const std::optional<uint8_t> own_slot = picker.pick(event)) {
        send_transfer(ActionType::DEPOSIT_ITEM, *own_slot);
        return true;
    }

    if (e.is_left_click()) {
        if (const std::optional<uint8_t> chest_slot = panel.slot_at(e.x(), e.y())) {
            send_transfer(ActionType::WITHDRAW_ITEM, *chest_slot);
            return true;
        }
    }
    return e.is_ui_input();
}

void ChestInput::send_transfer(ActionType type, uint8_t slot) {
    network.send_action(ActionFactory::transfer(type, panel.chest_position(), slot));
}
