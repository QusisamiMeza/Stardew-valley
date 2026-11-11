#include "skull.h"

#include <cstdlib>

bool Skull::pop_pending_flame(FlameProjectile& out_flame) {
    if (!has_pending_flame) {
        return false;
    }
    out_flame = pending_flame;
    has_pending_flame = false;
    return true;
}

// TODO: deberia usar el Rng del proyecto en vez de std::rand.
void Skull::perform_attack() {
    if (action_time_left > 0.0f || !has_prey()) {
        return;
    }

    // Verde: el doble de dano y la mitad de velocidad que la azul.
    const FlameType chosen = (std::rand() % 2 == 0) ? FlameType::BLUE : FlameType::GREEN;
    const uint16_t flame_dmg = (chosen == FlameType::GREEN) ? damage * 2 : damage;
    const float flame_spd =
            (chosen == FlameType::GREEN) ? base_flame_speed * 0.5f : base_flame_speed;

    const Position origin = position();
    const Position prey = get_prey();
    pending_flame = FlameProjectile{origin, Position(prey.x - origin.x, prey.y - origin.y),
                                    flame_spd, flame_dmg, chosen};
    has_pending_flame = true;
    action_time_left = attack_cooldown;
}
