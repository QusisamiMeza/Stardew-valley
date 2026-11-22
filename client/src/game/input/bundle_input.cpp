#include "bundle_input.h"

#include <optional>
#include <string>
#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

BundleInput::BundleInput(ClientNetwork& network, const GameRenderer& renderer,
                         const WorldSnapshot& snapshot, BundlePanel& panel):
        network(network), renderer(renderer), snapshot(snapshot), panel(panel), commands() {}

bool BundleInput::handle_event(const SDL_Event& event) {
    return panel.is_open() ? handle_open(event) : try_open(event);
}

bool BundleInput::captures_keyboard() const { return panel.is_open(); }

bool BundleInput::try_open(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }
    const WorldPoint target = renderer.get_camera().screen_to_world(event.button.x, event.button.y);
    const std::optional<BundleType> bundle = renderer.bundle_at(snapshot, target);
    if (!bundle) {
        return false;
    }
    panel.open(*bundle);
    return true;
}

bool BundleInput::handle_open(const SDL_Event& event) {
    if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_ESCAPE) {
        panel.close();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        if (panel.adjust_amount(event.button.x, event.button.y)) {
            return true;
        }
        if (panel.hit_donate(event.button.x, event.button.y)) {
            donate();
            return true;
        }
    }

    return SWALLOWED.count(event.type) > 0;
}

void BundleInput::donate() {
    const std::optional<BundleType> bundle = panel.current();
    if (!bundle) {
        return;
    }
    for (const std::string& command: commands.for_items(*bundle, panel.amounts())) {
        network.send_chat(ChatMessage{ChatMessageType::PUBLIC, "", "", command});
    }
    panel.clear_amounts();
}
