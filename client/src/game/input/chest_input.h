#ifndef CHEST_INPUT_H
#define CHEST_INPUT_H

#include "../../network/client_network.h"
#include "../chest/chest_panel.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"

class ChestInput: public InputLayer {
public:
    ChestInput(ClientNetwork& network, const GameRenderer& renderer, const WorldSnapshot& snapshot,
               ChestPanel& panel);

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    ChestPanel& panel;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
};

#endif  // CHEST_INPUT_H
