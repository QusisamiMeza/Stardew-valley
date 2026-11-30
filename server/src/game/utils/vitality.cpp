#include "vitality.h"

#include <algorithm>
#include <limits>

uint16_t Vitality::get_health() const { return current_health; }
uint16_t Vitality::get_max_health() const { return max_health; }
uint16_t Vitality::get_energy() const { return current_energy; }
uint16_t Vitality::get_max_energy() const { return max_energy; }

void Vitality::restore_state(uint16_t cur_hp, uint16_t max_hp, uint16_t cur_nrg, uint16_t max_nrg) {
    max_health = max_hp;
    current_health = cur_hp;
    max_energy = max_nrg;
    current_energy = cur_nrg;
}

uint8_t Vitality::health_percent() const {
    return max_health == 0 ? 0 : static_cast<uint8_t>((current_health * 100) / max_health);
}

uint8_t Vitality::energy_percent() const {
    return max_energy == 0 ? 0 : static_cast<uint8_t>((current_energy * 100) / max_energy);
}

bool Vitality::is_exhausted() const { return current_energy * 10 <= max_energy; }

bool Vitality::is_badly_hurt() const { return current_health * 5 <= max_health; }

bool Vitality::is_unconscious() const { return current_health == 0 || current_energy == 0; }

void Vitality::take_damage(uint16_t amount) { current_health -= std::min(amount, current_health); }

void Vitality::spend_energy(uint16_t amount) { current_energy -= std::min(amount, current_energy); }

void Vitality::restore_full() {
    current_health = max_health;
    current_energy = max_energy;
}

void Vitality::restore_half() {
    current_health = max_health / 2;
    current_energy = max_energy / 2;
}

void Vitality::set_health(uint16_t amount) {
    current_health = amount;
    if (current_health > max_health) {
        max_health = current_health;
    }
}

void Vitality::set_energy(uint16_t amount) {
    current_energy = amount;
    if (current_energy > max_energy) {
        max_energy = current_energy;
    }
}

void Vitality::boost_max_stats(uint16_t percentage) {
    const uint32_t extra_health = (static_cast<uint32_t>(max_health) * percentage) / 100;
    max_health = add_saturating(max_health, extra_health);
    current_health = add_saturating(current_health, extra_health);

    const uint32_t extra_energy = (static_cast<uint32_t>(max_energy) * percentage) / 100;
    max_energy = add_saturating(max_energy, extra_energy);
    current_energy = add_saturating(current_energy, extra_energy);
}

uint16_t Vitality::add_saturating(uint16_t current, uint32_t amount) const {
    const uint32_t limit = std::numeric_limits<uint16_t>::max();
    const uint32_t total = static_cast<uint32_t>(current) + amount;
    return static_cast<uint16_t>(std::min(total, limit));
}
