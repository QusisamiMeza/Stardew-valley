#include "chest_system.h"

#include <algorithm>
#include <iostream>

#include "../utils/interaction.h"

bool ChestSystem::can_place(const Farm& farm, const Zone& zone, TilePos tile,
                            const PlayerRegistry* players) const {
    if (zone.type() != ZoneType::HOUSE) {
        return false;
    }

    if (!can_hold_chest(zone, tile) || farm.is_protected_cell(zone, tile) ||
        farm.chest_at(zone.id(), tile) != nullptr ||
        farm.has_decoration_at(zone.id(), tile, PlacementSurface::FLOOR)) {
        return false;
    }

    if (players != nullptr) {
        // Encima de un jugador lo dejaria trabado: el movimiento lo frenaria en
        // cualquier direccion mientras alguna esquina de su hitbox toque el cofre.
        for (const auto& [id, other]: players->all()) {
            // cppcheck-suppress useStlAlgorithm
            if (other.zone_id() == zone.id() && interaction::touches_tile(other.get_body(), tile)) {
                return false;
            }
        }
    }

    return true;
}

bool ChestSystem::place(Farm& farm, Player& player_ref, const PlayerRegistry& players,
                        const Zone& zone, TilePos tile, uint16_t energy_cost) const {
    if (player_ref.get_current_tool() != ItemType::CHEST) {
        return false;
    }

    if (!can_place(farm, zone, tile, &players)) {
        return false;
    }

    // Desde aca es un obstaculo: Farm::collect_bodies junta su cuerpo.
    if (!farm.place_chest(tile, zone.id())) {
        return false;
    }

    // Se cobra al final y solo si se coloco.
    player_ref.consume_equipped();
    player_ref.spend_energy(energy_cost);

    // TODO: print temporal hasta que el cliente dibuje los cofres.
    std::cout << "Jugador " << player_ref.get_id() << " coloca un cofre en la celda (" << tile.x
              << ", " << tile.y << ")\n";
    return true;
}

bool ChestSystem::deposit(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                          uint8_t player_slot) const {
    if (zone.type() != ZoneType::HOUSE) {
        return false;
    }

    Chest* chest = farm.chest_at(zone.id(), tile);
    if (chest == nullptr) {
        return false;
    }

    const InventorySlot source = player_ref.get_slot(player_slot);
    if (source.type == ItemType::NONE || source.quantity == 0) {
        return false;
    }

    // Solo se saca del jugador lo que entra en el cofre: el resto se queda.
    const uint32_t space = chest->get_items().available_space_for(source.type, source.quality);
    const uint32_t amount = std::min(static_cast<uint32_t>(source.quantity), space);

    // Vuelve vacio si era una herramienta: no se guardan.
    const InventorySlot taken = player_ref.take_from_slot(player_slot, amount);
    if (taken.quantity == 0) {
        return false;
    }

    chest->get_items().add_item(taken.type, taken.quantity, taken.quality);
    return true;
}

bool ChestSystem::withdraw(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                           uint8_t chest_slot) const {
    if (zone.type() != ZoneType::HOUSE) {
        return false;
    }

    Chest* chest = farm.chest_at(zone.id(), tile);
    if (chest == nullptr || chest_slot >= chest->get_items().size()) {
        return false;
    }

    const InventorySlot source = chest->get_items().slot_at(chest_slot);
    if (source.type == ItemType::NONE || source.quantity == 0) {
        return false;
    }

    // Solo se saca del cofre lo que entra en el inventario: el resto se queda.
    const uint32_t space = player_ref.available_space_for(source.type, source.quality);
    const uint32_t amount = std::min(static_cast<uint32_t>(source.quantity), space);

    const InventorySlot taken = chest->get_items().take_from_slot(chest_slot, amount);
    if (taken.quantity == 0) {
        return false;
    }

    player_ref.add_item(taken.type, taken.quantity, taken.quality);
    return true;
}
