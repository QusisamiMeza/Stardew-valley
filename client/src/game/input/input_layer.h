#ifndef INPUT_LAYER_H
#define INPUT_LAYER_H

#include <SDL2/SDL.h>

class InputLayer {
public:
    virtual ~InputLayer() = default;

    virtual bool handle_event(const SDL_Event& event) = 0;
    virtual bool captures_keyboard() const { return false; }
};

#endif  // INPUT_LAYER_H
