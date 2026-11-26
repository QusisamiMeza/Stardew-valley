#include "bed_system.h"

bool BedSystem::place(Farm& farm, Player& player_ref, const Zone& zone, TilePos origin,
                      uint16_t energy_cost) const {
    if (zone.type() != ZoneType::HOUSE) {
        return false;
    }

    if (player_ref.get_current_tool() != ItemType::BED) {
        return false;
    }

    if (!can_hold_bed(zone, origin)) {
        return false;
    }

    if (!farm.place_bed(player_ref.name(), origin, zone.id())) {
        return false;
    }

    player_ref.consume_equipped();
    return true;
}
