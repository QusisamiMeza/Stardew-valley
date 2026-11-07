#ifndef INVENTORY_H
#define INVENTORY_H

#include <cstdint>
#include <vector>

#include "../protocol_enums.h"

// La capacidad del inventario y el tope de apilado son logica de negocio del juego,
// no del protocolo: el protocolo solo transporta los slots.

// Un slot del inventario: tipo de item, cantidad y calidad.
struct InventorySlot {
    ItemType type = ItemType::NONE;
    uint8_t quantity = 0;
    uint8_t quality = 0;
};

// Inventario de un jugador. Viaja por su propio evento (ServerEventType::INVENTORY_UPDATE)
// y solo al dueño del inventario, en lugar de dentro de cada WorldSnapshot: es estado
// privado por jugador y solo le importa al dueño.
struct Inventory {
    uint32_t player_id = 0;
    uint8_t equipped_slot = 0;
    std::vector<InventorySlot> slots;
};

#endif  // INVENTORY_H
