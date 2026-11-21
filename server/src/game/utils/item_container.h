#ifndef ITEM_CONTAINER_H
#define ITEM_CONTAINER_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../../../common/protocol/messages/inventory.h"
#include "../../../../common/protocol/protocol_enums.h"

// Tope de unidades por pila.
const int MAX_UNITS = 50;

// Un conjunto de slots que apila por tipo y calidad. Lo usan el inventario del
// jugador (9 slots) y los cofres (30)
class ItemContainer {
public:
    explicit ItemContainer(std::size_t capacity);

    std::size_t size() const;

    // Precondicion: index < size().
    const InventorySlot& slot_at(std::size_t index) const;

    // Pisa el slot tal cual, sin apilar. Para restaurar una partida guardada.
    // Un indice fuera de rango se ignora.
    void set_slot(std::size_t index, const InventorySlot& slot);

    const std::vector<InventorySlot>& all() const;

    // Primero completa las pilas que ya tienen ese tipo y esa calidad, y
    // despues abre slots vacios. Devuelve lo que NO entro (0 si entro todo).
    uint32_t add_item(ItemType type, uint32_t quantity, uint8_t quality = 0);

    // La maxima cantidad de ese tipo y calidad que todavia entra.
    uint32_t available_space_for(ItemType type, uint8_t quality = 0) const;

    // Total de unidades de ese tipo, sumando todos los slots y calidades.
    uint32_t count_item(ItemType type) const;

    // Total de unidades de ese tipo con calidad igual o mejor que la pedida.
    uint32_t count_item(ItemType type, Quality minimum_quality) const;

    // Total de unidades de ese tipo con la calidad exacta pedida.
    uint32_t count_item_exact(ItemType type, Quality exact_quality) const;

    // Saca esa cantidad del tipo dado, sin mirar la calidad. False si no
    // alcanza, y en ese caso no modifica nada.
    bool remove_item(ItemType type, uint32_t quantity);

    // Igual, pero solo de las pilas con calidad igual o mejor que la pedida.
    bool remove_item(ItemType type, uint32_t quantity, Quality minimum_quality);

    // Igual, pero solo de las pilas con la calidad exacta pedida.
    bool remove_item_exact(ItemType type, uint32_t quantity, Quality exact_quality);

    // Saca hasta `quantity` unidades de ese slot y devuelve lo que saco, con
    // su tipo y calidad. Slot vacio (NONE, 0) si el indice no existe o no
    // habia nada.
    InventorySlot take_from_slot(std::size_t index, uint32_t quantity);

private:
    std::vector<InventorySlot> slots;
};

#endif  // ITEM_CONTAINER_H
