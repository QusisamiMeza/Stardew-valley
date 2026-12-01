#ifndef SETTINGS_INPUT_H
#define SETTINGS_INPUT_H

#include "../../network/client_network.h"
#include "../audio/audio_manager.h"
#include "../settings/settings_menu.h"

#include "input_layer.h"

class SettingsInput: public InputLayer {
public:
    SettingsInput(ClientNetwork& network, SettingsMenu& menu, AudioManager& audio);

    // Abre el menu con el engranaje y maneja sus botones, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras el menu esta abierto
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    SettingsMenu& menu;
    AudioManager& audio;

    bool handle_open(const SDL_Event& event);
    bool try_open(const SDL_Event& event);

    // true si el click cayo en algun elemento del menu
    bool handle_click(int x, int y);

    // true si el click cayo en un + o un - de volumen
    bool change_volume(int x, int y);
};

#endif  // SETTINGS_INPUT_H
