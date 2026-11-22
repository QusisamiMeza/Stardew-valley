#ifndef BUNDLE_INPUT_H
#define BUNDLE_INPUT_H

#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"

class BundleInput: public InputLayer {
public:
    BundleInput(const GameRenderer& renderer, const WorldSnapshot& snapshot);

    bool handle_event(const SDL_Event& event) override;

private:
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
};

#endif  // BUNDLE_INPUT_H
