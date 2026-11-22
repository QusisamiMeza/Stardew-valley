#include "bundle_input.h"

#include <iostream>
#include <optional>

BundleInput::BundleInput(const GameRenderer& renderer, const WorldSnapshot& snapshot):
        renderer(renderer), snapshot(snapshot) {}

bool BundleInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }

    const WorldPoint target = renderer.get_camera().screen_to_world(event.button.x, event.button.y);
    const std::optional<BundleType> bundle = renderer.bundle_at(snapshot, target);
    if (!bundle) {
        return false;
    }

    return true;
}
