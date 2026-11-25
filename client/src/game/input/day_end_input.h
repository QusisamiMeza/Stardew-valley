#ifndef DAY_END_INPUT_H
#define DAY_END_INPUT_H

#include "../../network/client_network.h"
#include "../render/day_end_screen.h"

#include "input_layer.h"

class DayEndInput: public InputLayer {
public:
    DayEndInput(ClientNetwork& network, DayEndScreen& screen);

    bool handle_event(const SDL_Event& event) override;
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    DayEndScreen& screen;
};

#endif  // DAY_END_INPUT_H
