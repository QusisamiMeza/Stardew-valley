#ifndef SLOT_INPUT_H
#define SLOT_INPUT_H

#include "../../network/client_network.h"

#include "input_layer.h"

class SlotInput: public InputLayer {
public:
    explicit SlotInput(ClientNetwork& network);

    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
};

#endif  // SLOT_INPUT_H
