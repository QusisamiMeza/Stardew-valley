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
            farm.find_animals_in_reach(player_pos, ANIMAL_INTERACTION_REACH);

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
