#include "world_input.h"

WorldInput::WorldInput(ClientNetwork& network): network(network) {}

bool WorldInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_MOUSEBUTTONDOWN || event.button.button != SDL_BUTTON_LEFT) {
        return false;
    }

    // Los campos de posicion van en cero a proposito: el server resuelve
    // solo sobre que celda actua segun la posicion y el facing del personaje.
    network.send_action(Action{.type = ActionType::USE_TOOL,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = 0,
                               .item_slot = 0});
    return true;
}
