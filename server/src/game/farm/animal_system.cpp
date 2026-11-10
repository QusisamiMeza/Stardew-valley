#include "animal_system.h"

#include "../game_limits.h"

#include "animal.h"

std::size_t AnimalSystem::collect(Farm& farm, Player& player_ref, const Zone& zone,
                                  uint16_t energy_cost) const {
    if (zone.type() != ZoneType::FARM || player_ref.is_unconscious()) {
        return 0;
    }

    const Position player_pos = player_ref.position();
    const std::vector<Animal*> nearby_animals =
            farm.find_animals_in_reach(player_pos, INTERACTION_REACH);

    std::size_t collected = 0;
    for (Animal* animal: nearby_animals) {
        if (animal == nullptr || !animal->is_ready()) {
            continue;
        }
        const AnimalData& data = animal->get_animal_data();
        if (player_ref.available_space_for(data.product, 0) == 0) {
            continue;
        }
        const ItemType product = animal->collect();
        if (product != ItemType::NONE) {
            player_ref.add_item(product, 1, 0);
            ++collected;
        }
    }

    // La energia se cobra una sola vez y solo si se recolecto algo.
    if (collected > 0) {
        player_ref.spend_energy(energy_cost);
    }
    return collected;
}

bool AnimalSystem::collect_one(Farm& farm, Player& player_ref, const Zone& zone, TilePos tile,
                               uint16_t energy_cost) const {
    const ZoneType type = zone.type();
    if (type != ZoneType::FARM && type != ZoneType::BARN) {
        return false;
    }
    if (player_ref.is_unconscious()) {
        return false;
    }

    Animal* animal = farm.animal_at(tile);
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
    return true;
}
