#include "furniture_system.h"

#include "../utils/interaction.h"

bool FurnitureSystem::place(Farm& farm, Player& player_ref, const PlayerRegistry& players,
                            const Zone& zone, TilePos tile, ItemType furniture,
                            uint16_t energy_cost) const {
    if (zone.type() != ZoneType::HOUSE && zone.type() != ZoneType::FARM) {
        return false;
    }

    if (player_ref.get_current_tool() != furniture) {
        return false;
    }

    if (!can_hold_furniture(zone, tile)) {
        return false;
    }

    if (farm.chest_at(zone.id(), tile) != nullptr ||
        farm.furniture_at(zone.id(), tile) != nullptr) {
        return false;
    }

    if (zone.type() == ZoneType::FARM &&
        (farm.is_tilled(tile) || farm.has_animal_at(zone.id(), tile))) {
        return false;
    }

    // Encima de un jugador lo dejaria trabado, igual que pasa con los cofres.
    for (const auto& [id, other]: players.all()) {
        // cppcheck-suppress useStlAlgorithm
        if (other.zone_id() == zone.id() && interaction::touches_tile(other.get_body(), tile)) {
            return false;
        }
    }

    if (!farm.place_furniture(tile, zone.id(), furniture)) {
        return false;
    }

    player_ref.consume_equipped();
    player_ref.spend_energy(energy_cost);
    return true;
}
