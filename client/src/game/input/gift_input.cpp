#include "gift_input.h"

#include <string>

#include "action_factory.h"
#include "sdl_event.h"

GiftInput::GiftInput(ClientNetwork& network, GameRenderer& renderer, const WorldSnapshot& snapshot,
                     const Inventory& inventory):
        network(network), renderer(renderer), snapshot(snapshot), picker(renderer, inventory) {}

bool GiftInput::handle_event(const SDL_Event& event) {
    if (!renderer.gift().is_active()) {
        return try_start(event);
    }
    return handle_choosing(event);
}

bool GiftInput::try_start(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click()) {
        return false;
    }
    const WorldPoint point = renderer.get_camera().screen_to_world(e.x(), e.y());
    const std::optional<uint32_t> target = renderer.player_at(snapshot, point);
    if (!target) {
        return false;
    }
    renderer.gift().open(*target);
    notify("Elige que regalar con (1-9 o clic en el inventario). Esc para cancelar.");
    return true;
}

bool GiftInput::handle_choosing(const SDL_Event& event) {
    const SdlEvent e(event);
    if (e.is_key_press(SDLK_ESCAPE)) {
        renderer.gift().close();
        notify("Regalo cancelado.");
        return true;
    }

    const std::optional<uint8_t> slot = picker.pick(event);
    if (slot) {
        send_gift(*slot, *renderer.gift().target());
        renderer.gift().close();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN) {
        return try_start(event);
    }
    return false;
}

void GiftInput::send_gift(uint8_t slot, uint32_t target_id) {
    network.send_action(ActionFactory::select_slot(slot));
    network.send_action(ActionFactory::give_gift(slot, target_id));
}

void GiftInput::notify(const std::string& text) {
    renderer.chat().add(ChatMessage{ChatMessageType::SYSTEM_INFO, "Regalo", "", text});
}
