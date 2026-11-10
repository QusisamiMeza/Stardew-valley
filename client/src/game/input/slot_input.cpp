#include "slot_input.h"

#include <cstdint>

// Cantidad de slots del inventario. Duplica el INVENTORY_SIZE del server
// porque ese vive en server/game/player.h y el cliente no lo puede incluir.
// Deberia salir de la config compartida.
constexpr uint8_t INVENTORY_SLOTS = 9;

SlotInput::SlotInput(ClientNetwork& network): network(network) {}

bool SlotInput::handle_event(const SDL_Event& event) {
    if (event.type != SDL_KEYDOWN || event.key.repeat) {
        return false;
    }

    const SDL_Keycode key = event.key.keysym.sym;
    if (key < SDLK_1 || key >= SDLK_1 + INVENTORY_SLOTS) {
        return false;
    }

    // Los campos de posicion van en cero a proposito: el server resuelve
    // solo sobre que celda actua segun la posicion y el facing del personaje
    // del cliente, este último no se la dice.
    network.send_action(Action{.type = ActionType::SELECT_SLOT,
                               .target_x = 0.0f,
                               .target_y = 0.0f,
                               .target_entity_id = 0,
                               .item_slot = static_cast<uint8_t>(key - SDLK_1)});
    return true;
}
