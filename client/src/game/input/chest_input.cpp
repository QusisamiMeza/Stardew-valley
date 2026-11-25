#include "chest_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

ChestInput::ChestInput(ClientNetwork& network, const GameRenderer& renderer,
                       const WorldSnapshot& snapshot, ChestPanel& panel):
        network(network), renderer(renderer), snapshot(snapshot), panel(panel) {}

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
    const bool escape = event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE;
    const bool close_click = event.type == SDL_MOUSEBUTTONDOWN &&
                             event.button.button == SDL_BUTTON_LEFT &&
                             panel.hit_close(event.button.x, event.button.y);
    if (escape || close_click) {
        panel.close();
        return true;
    }
    return SWALLOWED.count(event.type) > 0;
}
