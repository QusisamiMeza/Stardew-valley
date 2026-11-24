#include "settings_input.h"

#include <unordered_set>

namespace {
const std::unordered_set<Uint32> SWALLOWED = {SDL_KEYDOWN, SDL_KEYUP, SDL_TEXTINPUT,
                                              SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP};
}  // namespace

SettingsInput::SettingsInput(ClientNetwork& network, SettingsMenu& menu, AudioManager& audio):
        network(network), menu(menu), audio(audio) {
    menu.set_music_level(audio.music_level());
    menu.set_sound_effects_level(audio.sound_effects_level());
}

bool SettingsInput::captures_keyboard() const { return menu.is_open(); }

bool SettingsInput::handle_event(const SDL_Event& event) {
    if (!menu.is_open()) {
        return try_open(event);
    }
    return handle_open(event);
}

bool SettingsInput::try_open(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT ||
        !menu.hit_gear(event.button.x, event.button.y)) {
        return false;
    }
    menu.toggle();
    return true;
}

bool SettingsInput::handle_open(const SDL_Event& event) {
    if (event.type == SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym == SDLK_ESCAPE) {
        menu.close();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
        menu.hit_close(event.button.x, event.button.y)) {
        menu.close();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
        menu.hit_gear(event.button.x, event.button.y)) {
        menu.toggle();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
        menu.hit_multiplayer_button(event.button.x, event.button.y)) {
        network.enable_multiplayer();
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
        menu.hit_exit(event.button.x, event.button.y)) {
        SDL_Event quit{};
        quit.type = SDL_QUIT;
        SDL_PushEvent(&quit);
        return true;
    }

    if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
        const int delta = menu.hit_music_up(event.button.x, event.button.y)   ? 1 :
                          menu.hit_music_down(event.button.x, event.button.y) ? -1 :
                                                                                0;
        if (delta != 0) {
            audio.change_music_level(delta);
            menu.set_music_level(audio.music_level());
            return true;
        }

        const int sound_effects_delta =
                menu.hit_sound_effects_up(event.button.x, event.button.y)   ? 1 :
                menu.hit_sound_effects_down(event.button.x, event.button.y) ? -1 :
                                                                              0;
        if (sound_effects_delta != 0) {
            audio.change_sound_effects_level(sound_effects_delta);
            menu.set_sound_effects_level(audio.sound_effects_level());
            return true;
        }
    }

    return SWALLOWED.count(event.type) > 0;
}
