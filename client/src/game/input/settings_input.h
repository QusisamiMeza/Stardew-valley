#ifndef SETTINGS_INPUT_H
#define SETTINGS_INPUT_H

#include "../../network/client_network.h"
#include "../audio/audio_manager.h"
#include "../settings/settings_menu.h"

#include "input_layer.h"

class SettingsInput: public InputLayer {
public:
    SettingsInput(ClientNetwork& network, SettingsMenu& menu, AudioManager& audio);

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    SettingsMenu& menu;
    AudioManager& audio;

    bool handle_open(const SDL_Event& event);
    bool try_open(const SDL_Event& event);

    // true si el click cayó en algún elemento del menú
    bool handle_click(int x, int y);

    // true si el click cayó en un + o un - de volumen
    bool change_volume(int x, int y);
};

#endif  // SETTINGS_INPUT_H
