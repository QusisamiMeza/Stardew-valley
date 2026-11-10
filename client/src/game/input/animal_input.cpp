#include "animal_input.h"

AnimalInput::AnimalInput(ClientNetwork& network, const GameRenderer& renderer,
                         const WorldSnapshot& snapshot):
        network(network), renderer(renderer), snapshot(snapshot) {}

bool AnimalInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }

    const WorldPoint target = renderer.get_camera().screen_to_world(event.button.x, event.button.y);
    if (!renderer.is_animal_at(snapshot, target)) {
        return false;
    }

    network.send_action(Action{.type = ActionType::INTERACT,
                               .target_x = target.x,
                               .target_y = target.y,
                               .target_entity_id = 0,
                               .item_slot = 0});
    return true;
}
