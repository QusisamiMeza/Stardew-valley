#ifndef INVENTORY_H
#define INVENTORY_H

#include <cstdint>
#include <vector>

#include "../protocol_enums.h"

// La capacidad del inventario y el tope de apilado son logica de negocio del juego,
// no del protocolo: el protocolo solo transporta los slots.

// Un slot del inventario: tipo de item, cantidad y calidad.
struct InventorySlot {
    ItemType type;
    uint8_t quantity;
    uint8_t quality;
};

// Inventario de un jugador:
// TODO: Creo que tendria sentido un mensaje propio p.ej. un nuevo ServerEventType::INVENTORY_UPDATE) que se envie al dueño
// cuando su inventario cambie, en lugar de meterlo en cada WorldSnapshot
struct Inventory {
    std::vector<InventorySlot> slots;
};

#endif // INVENTORY_H
