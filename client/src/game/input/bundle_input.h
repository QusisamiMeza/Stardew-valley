#ifndef BUNDLE_INPUT_H
#define BUNDLE_INPUT_H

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

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    BundlePanel& panel;
    DonationCommands commands;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
    void donate();
};

#endif  // BUNDLE_INPUT_H
