#ifndef GIFT_INPUT_H
#define GIFT_INPUT_H

#include <cstdint>
#include <string>

#include "../../network/client_network.h"
#include "../render/game_renderer.h"
#include "messages/world_snapshot.h"

#include "input_layer.h"
#include "slot_picker.h"

class GiftInput: public InputLayer {
public:
    GiftInput(ClientNetwork& network, GameRenderer& renderer, const WorldSnapshot& snapshot,
              const Inventory& inventory);

    // Elige a quien regalar y que, true si consumio el evento
    bool handle_event(const SDL_Event& event) override;

private:
    ClientNetwork& network;
    GameRenderer& renderer;
    const WorldSnapshot& snapshot;
    SlotPicker picker;

    bool try_start(const SDL_Event& event);
    bool handle_choosing(const SDL_Event& event);
    void send_gift(uint8_t slot, uint32_t target_id);
    void notify(const std::string& text);
};

#endif  // GIFT_INPUT_H
