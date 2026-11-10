#ifndef NPC_INPUT_H
#define NPC_INPUT_H

#include "../../network/client_network.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"

class NpcInput: public InputLayer {
public:
    NpcInput(ClientNetwork& network, const GameRenderer& renderer, const WorldSnapshot& snapshot);

    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
};

#endif  // NPC_INPUT_H
