#include "world_input.h"

#include "action_factory.h"
#include "sdl_event.h"

WorldInput::WorldInput(ClientNetwork& network, const Camera& camera):
        network(network), camera(camera) {}

bool WorldInput::handle_event(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click()) {
        return false;
    }

    network.send_action(ActionFactory::use_tool(camera.screen_to_world(e.x(), e.y())));
    return true;
}
