#include "world_input.h"

WorldInput::WorldInput(ClientNetwork& network, const Camera& camera):
        network(network), camera(camera) {}

bool WorldInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }

    const WorldPoint target = camera.screen_to_world(event.button.x, event.button.y);

    network.send_action(Action{.type = ActionType::USE_TOOL,
                               .target_x = target.x,
                               .target_y = target.y,
                               .target_entity_id = 0,
                               .item_slot = 0});
    return true;
}
