#include "interact_input.h"

#include <utility>

#include "action_factory.h"
#include "sdl_event.h"

InteractInput::InteractInput(ClientNetwork& network, const Camera& camera, TargetCheck is_target):
        network(network), camera(camera), is_target(std::move(is_target)) {}

bool InteractInput::handle_event(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click()) {
        return false;
    }

    const WorldPoint target = camera.screen_to_world(e.x(), e.y());
    if (!is_target(target)) {
        return false;
    }

    network.send_action(ActionFactory::interact(target));
    return true;
}
