#ifndef SLOT_INPUT_H
#define SLOT_INPUT_H

#include "../../network/client_network.h"

#include "input_layer.h"
#include "slot_picker.h"

class SlotInput: public InputLayer {
public:
    SlotInput(ClientNetwork& network, const GameRenderer& renderer, const Inventory& inventory);

    // Equipa el casillero elegido con 1-9 o click, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    SlotPicker picker;
};

#endif  // SLOT_INPUT_H
