#ifndef INPUT_LAYER_H
#define INPUT_LAYER_H

#include <SDL2/SDL.h>

class InputLayer {
public:
    virtual ~InputLayer() = default;

    virtual bool handle_event(const SDL_Event& event) = 0;
};

#endif  // INPUT_LAYER_H
