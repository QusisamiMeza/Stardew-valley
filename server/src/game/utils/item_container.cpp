#include "item_container.h"

#include <algorithm>

namespace {

// Pasa del sobrante a la pila lo que quepa hasta MAX_UNITS.
void fill_slot(InventorySlot& slot, uint32_t& left) {
    if (slot.quantity >= MAX_UNITS) {
        return;
    }
    const uint32_t room = static_cast<uint32_t>(MAX_UNITS - slot.quantity);
    const uint32_t moved = std::min(room, left);
    slot.quantity = static_cast<uint8_t>(slot.quantity + moved);
    left -= moved;
}

}  // namespace

ItemContainer::ItemContainer(std::size_t capacity): slots(capacity) {}

std::size_t ItemContainer::size() const { return slots.size(); }

const InventorySlot& ItemContainer::slot_at(std::size_t index) const { return slots[index]; }

void ItemContainer::set_slot(std::size_t index, const InventorySlot& slot) {
    if (index < slots.size()) {
        slots[index] = slot;
    }
}

const std::vector<InventorySlot>& ItemContainer::all() const { return slots; }

uint32_t ItemContainer::add_item(ItemType type, uint32_t quantity, uint8_t quality) {
    if (type == ItemType::NONE || quantity == 0) {
        return 0;
    }

    uint32_t left = quantity;

    // El enunciado apila por tipo Y calidad
    for (InventorySlot& slot: slots) {
        if (left == 0) {
            break;
        }
        if (slot.type == type && slot.quality == quality) {
            fill_slot(slot, left);
        }
    }

    // Lo que sobro abre slots nuevos, y puede necesitar mas de uno.
    for (InventorySlot& slot: slots) {
        if (left == 0) {
            break;
        }
        if (slot.type == ItemType::NONE) {
            slot.type = type;
            slot.quality = quality;
            slot.quantity = 0;
            fill_slot(slot, left);
        }
    }

    return left;
}

uint32_t ItemContainer::available_space_for(ItemType type, uint8_t quality) const {
    if (type == ItemType::NONE) {
        return 0;
    }

    uint32_t capacity = 0;
    for (const InventorySlot& slot: slots) {
        if (slot.type == type && slot.quality == quality) {
            if (slot.quantity < MAX_UNITS) {
                capacity += static_cast<uint32_t>(MAX_UNITS - slot.quantity);
            }
        } else if (slot.type == ItemType::NONE) {
            capacity += static_cast<uint32_t>(MAX_UNITS);
        }
    }
    return capacity;
}

uint32_t ItemContainer::count_item(ItemType type) const { return count_item(type, Quality::BASE); }

uint32_t ItemContainer::count_item(ItemType type, Quality minimum_quality) const {
    const uint8_t min_quality = static_cast<uint8_t>(minimum_quality);
    uint32_t total = 0;
    for (const InventorySlot& slot: slots) {
        if (slot.type == type && slot.quality >= min_quality) {
            // cppcheck-suppress useStlAlgorithm
            total += static_cast<uint32_t>(slot.quantity);
        }
    }
    return total;
}

uint32_t ItemContainer::count_item_exact(ItemType type, Quality exact_quality) const {
    const uint8_t target_quality = static_cast<uint8_t>(exact_quality);
    uint32_t total = 0;
    for (const InventorySlot& slot: slots) {
        if (slot.type == type && slot.quality == target_quality) {
            // cppcheck-suppress useStlAlgorithm
            total += static_cast<uint32_t>(slot.quantity);
        }
    }
    return total;
}

bool ItemContainer::remove_item(ItemType type, uint32_t quantity) {
    return remove_item(type, quantity, Quality::BASE);
}

bool ItemContainer::remove_item(ItemType type, uint32_t quantity, Quality minimum_quality) {
    if (quantity == 0) {
        return true;
    }

    if (count_item(type, minimum_quality) < quantity) {
        return false;
    }

    const uint8_t min_quality = static_cast<uint8_t>(minimum_quality);
    uint32_t remaining_to_remove = quantity;
    for (InventorySlot& slot: slots) {
        if (remaining_to_remove == 0) {
            break;
        }

        if (slot.type != type || slot.quality < min_quality) {
            continue;
        }

        if (slot.quantity <= remaining_to_remove) {
            remaining_to_remove -= slot.quantity;
            slot = InventorySlot{};
        } else {
            slot.quantity = static_cast<uint8_t>(slot.quantity - remaining_to_remove);
            remaining_to_remove = 0;
        }
    }

    return true;
}

bool ItemContainer::remove_item_exact(ItemType type, uint32_t quantity, Quality exact_quality) {
    if (quantity == 0) {
        return true;
    }

    if (count_item_exact(type, exact_quality) < quantity) {
        return false;
    }

    const uint8_t target_quality = static_cast<uint8_t>(exact_quality);
    uint32_t remaining_to_remove = quantity;
    for (InventorySlot& slot: slots) {
        if (remaining_to_remove == 0) {
            break;
        }

        if (slot.type != type || slot.quality != target_quality) {
            continue;
        }

        if (slot.quantity <= remaining_to_remove) {
            remaining_to_remove -= slot.quantity;
            slot = InventorySlot{};
        } else {
            slot.quantity = static_cast<uint8_t>(slot.quantity - remaining_to_remove);
            remaining_to_remove = 0;
        }
    }

    return true;
}

InventorySlot ItemContainer::take_from_slot(std::size_t index, uint32_t quantity) {
    if (index >= slots.size()) {
        return InventorySlot{};
    }

    InventorySlot& slot = slots[index];
    if (slot.type == ItemType::NONE || slot.quantity == 0 || quantity == 0) {
        return InventorySlot{};
    }

    const uint8_t moved =
            static_cast<uint8_t>(std::min(static_cast<uint32_t>(slot.quantity), quantity));
    const InventorySlot taken{slot.type, moved, slot.quality};

    slot.quantity = static_cast<uint8_t>(slot.quantity - moved);
    if (slot.quantity == 0) {
        slot = InventorySlot{};
    }
    return taken;
}
