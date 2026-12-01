#include "bundle_input.h"

#include <optional>
#include <string>
#include <vector>

#include "sdl_event.h"

BundleInput::BundleInput(ClientNetwork& network, const GameRenderer& renderer,
                         const WorldSnapshot& snapshot, BundlePanel& panel):
        network(network), renderer(renderer), snapshot(snapshot), panel(panel), commands() {
    key_handlers[SDLK_ESCAPE] = [this]() { close_panel(); };
    key_handlers[SDLK_RETURN] = [this]() { donate(); };
    key_handlers[SDLK_KP_ENTER] = [this]() { donate(); };
    key_handlers[SDLK_BACKSPACE] = [this]() { this->panel.erase_gold(); };
}

bool BundleInput::handle_event(const SDL_Event& event) {
    return panel.is_open() ? handle_open(event) : try_open(event);
}

bool BundleInput::captures_keyboard() const { return panel.is_open(); }

bool BundleInput::try_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (!e.is_left_click()) {
        return false;
    }
    const WorldPoint target = renderer.get_camera().screen_to_world(e.x(), e.y());
    const std::optional<BundleType> bundle = renderer.bundle_at(snapshot, target);
    if (!bundle) {
        return false;
    }
    panel.open(*bundle);
    SDL_StartTextInput();
    return true;
}

bool BundleInput::handle_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (event.type == SDL_TEXTINPUT) {
        panel.append_gold(event.text.text);
        return true;
    }

    if (event.type == SDL_KEYDOWN) {
        if (event.key.repeat && event.key.keysym.sym != SDLK_BACKSPACE) {
            return true;
        }
        const auto handler = key_handlers.find(event.key.keysym.sym);
        if (handler != key_handlers.end()) {
            handler->second();
        }
        return true;
    }

    if (e.is_left_click()) {
        if (panel.hit_close(e.x(), e.y())) {
            close_panel();
            return true;
        }
        if (panel.adjust_amount(e.x(), e.y())) {
            return true;
        }
        if (panel.hit_donate(e.x(), e.y())) {
            donate();
            return true;
        }
    }

    return e.is_ui_input();
}

void BundleInput::donate() {
    const std::optional<BundleType> bundle = panel.current();
    if (!bundle) {
        return;
    }

    std::vector<std::string> to_send = commands.for_items(*bundle, panel.amounts());
    if (const std::optional<uint32_t> gold = panel.take_gold()) {
        to_send.push_back(commands.for_gold(*gold));
    }

    for (const std::string& command: to_send) {
        network.send_chat(ChatMessage{ChatMessageType::PUBLIC, "", "", command});
    }
    panel.clear_amounts();
}

void BundleInput::close_panel() {
    panel.close();
    SDL_StopTextInput();
}
