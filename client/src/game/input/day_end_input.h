#ifndef DAY_END_INPUT_H
#define DAY_END_INPUT_H

#include "../../network/client_network.h"
#include "../render/day_end_screen.h"

#include "input_layer.h"

class DayEndInput: public InputLayer {
public:
    DayEndInput(ClientNetwork& network, DayEndScreen& screen);

    // Confirma el fin del dia con OK, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras se ve la pantalla de fin de dia
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    DayEndScreen& screen;
};

#endif  // DAY_END_INPUT_H
