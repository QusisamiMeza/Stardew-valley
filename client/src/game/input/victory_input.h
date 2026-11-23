#ifndef VICTORY_INPUT_H
#define VICTORY_INPUT_H

#include "../render/victory_screen.h"

#include "input_layer.h"

class VictoryInput: public InputLayer {
public:
    explicit VictoryInput(VictoryScreen& screen);

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    VictoryScreen& screen;
};

#endif  // VICTORY_INPUT_H
