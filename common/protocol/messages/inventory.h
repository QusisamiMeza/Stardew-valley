#ifndef INVENTORY_H
#define INVENTORY_H

#include <cstdint>
#include <vector>

#include "../protocol_enums.h"

// Capacidad del inventario del jugador.
// Inventario y Cofres: 9 objetos distintos, stacks de hasta 50 unidades.
constexpr uint8_t PLAYER_INVENTORY_CAPACITY = 9;
constexpr uint8_t INVENTORY_STACK_MAX = 50;

// Un slot del inventario: tipo de item, cantidad (1..INVENTORY_STACK_MAX) y calidad.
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
