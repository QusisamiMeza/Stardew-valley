#include "gift_input.h"

#include <string>

#include "../../constants.h"

GiftInput::GiftInput(ClientNetwork& network, GameRenderer& renderer, const WorldSnapshot& snapshot):
        network(network), renderer(renderer), snapshot(snapshot) {}

bool GiftInput::handle_event(const SDL_Event& event) {
    if (!renderer.gift().is_active()) {
        return try_start(event);
    }
    return handle_choosing(event);
}

bool GiftInput::try_start(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }
    const WorldPoint point = renderer.get_camera().screen_to_world(event.button.x, event.button.y);
    const std::optional<uint32_t> target = renderer.player_at(snapshot, point);
    if (!target) {
        return false;
    }
    renderer.gift().open(*target);
    notify("Elige que regalar con las teclas 1-9. Esc para cancelar.");
    return true;
}

bool GiftInput::handle_choosing(const SDL_Event& event) {
    if (event.type == SDL_MOUSEBUTTONDOWN) {
        return try_start(event);
    }
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return false;
    }

    const SDL_Keycode key = event.key.keysym.sym;
    if (key == SDLK_ESCAPE) {
        renderer.gift().close();
        notify("Regalo cancelado.");
        return true;
    }
    if (key >= SDLK_1 && key < SDLK_1 + INVENTORY_SLOTS) {
        send_gift(static_cast<uint8_t>(key - SDLK_1), *renderer.gift().target());
        renderer.gift().close();
        return true;
    }
    return false;
}

void GiftInput::send_gift(uint8_t slot, uint32_t target_id) {
    network.send_action(Action{.type = ActionType::SELECT_SLOT,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = 0,
                               .item_slot = slot});
    network.send_action(Action{.type = ActionType::GIVE_GIFT,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = target_id,
                               .item_slot = slot});
}

void GiftInput::notify(const std::string& text) {
    renderer.chat().add(ChatMessage{ChatMessageType::SYSTEM_INFO, "Regalo", "", text});
}
