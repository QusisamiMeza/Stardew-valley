#ifndef BUNDLE_INPUT_H
#define BUNDLE_INPUT_H

#include "../community_center/bundle_panel.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"

class BundleInput: public InputLayer {
public:
    BundleInput(const GameRenderer& renderer, const WorldSnapshot& snapshot, BundlePanel& panel);

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    BundlePanel& panel;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
};

#endif  // BUNDLE_INPUT_H
