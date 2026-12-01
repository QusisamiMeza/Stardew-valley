#ifndef INTERACT_INPUT_H
#define INTERACT_INPUT_H

#include <functional>

#include "../../network/client_network.h"
#include "../render/camera.h"
#include "../render/world_point.h"

#include "input_layer.h"

class InteractInput: public InputLayer {
public:
    using TargetCheck = std::function<bool(const WorldPoint&)>;

    // Al hacer click donde is_target da true manda INTERACT al server
    InteractInput(ClientNetwork& network, const Camera& camera, TargetCheck is_target);

    // Manda INTERACT si el click cae sobre un objetivo, true si lo hizo
    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    const Camera& camera;
    TargetCheck is_target;
};

#endif  // INTERACT_INPUT_H
