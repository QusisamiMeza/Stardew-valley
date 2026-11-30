#include "vampire.h"

#include <algorithm>
#include <limits>

void Vampire::bind_partner(Vampire* other) { partner = other; }

bool Vampire::is_in_frenzy() const { return partner != nullptr && !partner->is_alive(); }

void Vampire::refresh_stats() {
    const float factor = is_in_frenzy() ? 2.0f : 1.0f;
    if (get_type() == EnemyType::FEMALE_VAMPIRE) {
        // El frenesi duplica la velocidad: se topea para no atravesar paredes.
        speed = std::min(base_speed * factor, MAX_MOVE_SPEED);
    } else {
        const uint32_t multiplier = is_in_frenzy() ? 2 : 1;
        const uint32_t boosted = static_cast<uint32_t>(base_damage) * multiplier;
        const uint32_t max_damage = std::numeric_limits<uint16_t>::max();
        damage = static_cast<uint16_t>(std::min(boosted, max_damage));
    }
}

EnemyState Vampire::get_state() const {
    return is_in_frenzy() ? EnemyState::RAGE : EnemyState::NONE;
}

void Vampire::notify_blood_nearby() {
    if (!is_alive() && !reviving_by_blood) {
        reviving_by_blood = true;
        revive_timer = revive_delay;
    }
}

void Vampire::on_death(std::vector<ItemDropped>& /*drops*/, std::mt19937& /*gen*/) {
    reviving_by_blood = false;
    if (partner != nullptr) {
        partner->refresh_stats();
    }
}

void Vampire::update_dead(float delta_time) {
    // Sin sangre cerca no revive: se queda en el piso.
    if (!reviving_by_blood) {
        return;
    }

    revive_timer -= delta_time;
    if (revive_timer <= 0.0f) {
        reviving_by_blood = false;
        vitals.restore_full();
        refresh_stats();
        if (partner != nullptr) {
            partner->refresh_stats();
        }
    }
}
