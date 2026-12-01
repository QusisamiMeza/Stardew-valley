#ifndef WORLD_INPUT_H
#define WORLD_INPUT_H

#include "../../network/client_network.h"
#include "../render/camera.h"

#include "input_layer.h"

class WorldInput: public InputLayer {
public:
    explicit WorldInput(ClientNetwork& network, const Camera& camera);

    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    const Camera& camera;
};

#endif  // WORLD_INPUT_H
