#include "animal_system.h"

#include "animal.h"

std::size_t AnimalSystem::collect(Farm& farm, Player& player_ref, const Zone& zone,
                                  uint16_t energy_cost) const {
    if (zone.type() != ZoneType::FARM || player_ref.is_unconscious()) {
        return 0;
    }

    std::size_t collected = 0;
    for (const AnimalData& animal: all_animals()) {
        std::size_t ready = farm.ready_animal_count(animal.type);
        while (ready > 0 && player_ref.available_space_for(animal.product, 0) > 0) {
            if (farm.collect_ready(animal.type, 1) == 0) {
                break;
            }
            player_ref.add_item(animal.product, 1, 0);
            ++collected;
            --ready;
        }
    }

    // La energia se cobra una sola vez y solo si se recolecto algo.
    if (collected > 0) {
        player_ref.spend_energy(energy_cost);
    }
    return collected;
}
