#ifndef CHEST_INPUT_H
#define CHEST_INPUT_H

#include "../../network/client_network.h"
#include "../chest/chest_panel.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"
#include "slot_picker.h"

class ChestInput: public InputLayer {
public:
    ChestInput(ClientNetwork& network, const GameRenderer& renderer, const WorldSnapshot& snapshot,
               const Inventory& inventory, ChestPanel& panel);

    // Abre el cofre clickeado o mueve items con el panel abierto, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;
    // true mientras el panel esta abierto
    bool captures_keyboard() const override;

private:
    ClientNetwork& network;
    const GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    ChestPanel& panel;
    SlotPicker picker;

    bool try_open(const SDL_Event& event);
    bool handle_open(const SDL_Event& event);
    void send_transfer(ActionType type, uint8_t slot);
};

#endif  // CHEST_INPUT_H
