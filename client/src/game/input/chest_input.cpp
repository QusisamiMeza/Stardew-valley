#include "chest_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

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
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }

    const WorldPoint target = renderer.get_camera().screen_to_world(event.button.x, event.button.y);
    if (!renderer.is_chest_at(snapshot, target)) {
        return false;
    }

    network.send_action(Action{.type = ActionType::INTERACT,
                               .target_x = target.x,
                               .target_y = target.y,
                               .target_entity_id = 0,
                               .item_slot = 0});
    return true;
}

bool ChestInput::handle_open(const SDL_Event& event) {
    const bool left_click =
            event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT;
    const bool escape = event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE;
    if (escape || (left_click && panel.hit_close(event.button.x, event.button.y))) {
        panel.close();
        return true;
    }

    if (const std::optional<uint8_t> own_slot = picker.pick(event)) {
        send_transfer(ActionType::DEPOSIT_ITEM, *own_slot);
        return true;
    }

    if (left_click) {
        if (const std::optional<uint8_t> chest_slot =
                    panel.slot_at(event.button.x, event.button.y)) {
            send_transfer(ActionType::WITHDRAW_ITEM, *chest_slot);
            return true;
        }
    }
    return SWALLOWED.count(event.type) > 0;
}

void ChestInput::send_transfer(ActionType type, uint8_t slot) {
    const WorldPoint chest = panel.chest_position();
    network.send_action(Action{.type = type,
                               .target_x = chest.x,
                               .target_y = chest.y,
                               .target_entity_id = 0,
                               .item_slot = slot});
}
