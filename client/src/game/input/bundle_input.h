#ifndef BUNDLE_INPUT_H
#define BUNDLE_INPUT_H

#include <functional>
#include <map>

#include "../../network/client_network.h"
#include "../community_center/bundle_panel.h"
#include "../community_center/donation_commands.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"

class BundleInput: public InputLayer {
public:
    BundleInput(ClientNetwork& network, const GameRenderer& renderer, const WorldSnapshot& snapshot,
                BundlePanel& panel);

    // Abre la mision clickeada o maneja el panel abierto, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras el panel esta abierto
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    BundlePanel& panel;
    DonationCommands commands;
    std::map<SDL_Keycode, std::function<void()>> key_handlers;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
    void donate();
    void close_panel();
};

#endif  // BUNDLE_INPUT_H
