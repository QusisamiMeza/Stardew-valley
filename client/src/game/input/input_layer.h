#ifndef INPUT_LAYER_H
#define INPUT_LAYER_H

#include <SDL2/SDL.h>

class InputLayer {
public:
    virtual ~InputLayer() = default;

    // true si la capa consumio el evento y no sigue a las de abajo
    virtual bool handle_event(const SDL_Event& event) = 0;
    // true si la capa usa el teclado y el jugador no debe moverse
    virtual bool captures_keyboard() const { return false; }
};

#endif  // INPUT_LAYER_H
