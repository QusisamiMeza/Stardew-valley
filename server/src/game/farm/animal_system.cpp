#include "animal_system.h"

#include "../game_limits.h"

#include "animal.h"

bool AnimalSystem::collect_one(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                               uint16_t energy_cost, GameEventLog& events) const {
    if (zone.type() != ZoneType::BARN || player_ref.is_unconscious()) {
        return false;
    }

    Animal* animal = farm.animal_at(zone.id(), tile);
    if (animal == nullptr || !animal->is_ready()) {
        return false;
    }

    const AnimalData& data = animal->get_animal_data();
    if (player_ref.available_space_for(data.product, 0) == 0) {
        return false;
    }

    const ItemType product = animal->collect();
    if (product == ItemType::NONE) {
        return false;
    }

    player_ref.add_item(product, 1, 0);
    // La energia se cobra al final y solo si la accion se hizo.
    player_ref.spend_energy(energy_cost);

    const GameEventType event_type = data.type == AnimalType::COW ? GameEventType::MILK_COLLECTED :
                                                                    GameEventType::EGG_COLLECTED;
    events.record(GameEvent{.type = event_type,
                            .actor_id = player_ref.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});
    return true;
}
