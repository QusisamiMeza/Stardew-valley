#include "vampire.h"

void Vampire::bind_partner(Vampire* other) { partner = other; }

void Vampire::apply_role_bonus(float factor) {
    if (role == VampireRole::FEMALE) {
        speed *= factor;
    } else {
        damage = static_cast<uint16_t>(static_cast<float>(damage) * factor);
    }
}

void Vampire::enter_frenzy() {
    if (in_frenzy) {
        return;
    }
    in_frenzy = true;
    // "Duplica su habilidad especial" (enunciado).
    apply_role_bonus(2.0f);
}

void Vampire::notify_blood_nearby() {
    if (!is_alive() && !reviving_by_blood) {
        reviving_by_blood = true;
        revive_timer = revive_delay;
    }
}

void Vampire::on_death(std::vector<ItemDropped>& /*drops*/) {
    reviving_by_blood = false;
    if (partner != nullptr && partner->is_alive()) {
        partner->enter_frenzy();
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
    }
}
