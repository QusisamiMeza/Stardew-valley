#include "target.h"

InteractTarget resolve_interact_target(const Zone& zone, const Farm& farm, TilePos tile) {
    if (!zone.in_bounds(tile.x, tile.y)) {
        return NoTarget{};
    }

    if (const EntitySpawn* npc = zone.find_entity_at(EntityKind::NPC, tile.x, tile.y)) {
        return NpcTarget{npc};
    }

    const ZoneType type = zone.type();
    const bool animals_live_here = type == ZoneType::FARM || type == ZoneType::BARN;
    if (animals_live_here && farm.animal_at(tile) != nullptr) {
        return AnimalTarget{tile};
    }

    if (type == ZoneType::FARM && farm.crop_at(tile) != CropType::NONE) {
        return CropTarget{tile};
    }

    return NoTarget{};
}
