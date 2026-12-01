#include "settings_input.h"

#include "sdl_event.h"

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
    const SdlEvent e(event);
    if (!e.is_left_click() || !menu.hit_gear(e.x(), e.y())) {
        return false;
    }
    menu.toggle();
    return true;
}

bool SettingsInput::handle_open(const SDL_Event& event) {
    const SdlEvent e(event);
    if (e.is_key_press(SDLK_ESCAPE)) {
        menu.close();
        return true;
    }
    if (e.is_left_click() && handle_click(e.x(), e.y())) {
        return true;
    }
    return e.is_ui_input();
}

bool SettingsInput::handle_click(int x, int y) {
    if (menu.hit_close(x, y)) {
        menu.close();
        return true;
    }
    if (menu.hit_gear(x, y)) {
        menu.toggle();
        return true;
    }
    if (menu.hit_multiplayer_button(x, y)) {
        network.enable_multiplayer();
        return true;
    }
    if (menu.hit_exit(x, y)) {
        SdlEvent::request_quit();
        return true;
    }
    return change_volume(x, y);
}

bool SettingsInput::change_volume(int x, int y) {
    if (menu.hit_music_up(x, y) || menu.hit_music_down(x, y)) {
        audio.change_music_level(menu.hit_music_up(x, y) ? 1 : -1);
        menu.set_music_level(audio.music_level());
        return true;
    }
    if (menu.hit_sound_effects_up(x, y) || menu.hit_sound_effects_down(x, y)) {
        audio.change_sound_effects_level(menu.hit_sound_effects_up(x, y) ? 1 : -1);
        menu.set_sound_effects_level(audio.sound_effects_level());
        return true;
    }
    return false;
}
