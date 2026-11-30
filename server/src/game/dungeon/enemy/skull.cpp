#include "skull.h"

#include <algorithm>
#include <limits>
#include <random>

void Skull::perform_attack(std::mt19937& gen) {
    if (action_time_left > 0.0f || !has_prey()) {
        return;
    }

    const Position origin = position();
    const Position prey = get_prey();
    const Position flame_dir = normalized(Position(prey.x - origin.x, prey.y - origin.y));
    if (flame_dir.x == 0.0f && flame_dir.y == 0.0f) {
        // La presa esta justo encima: no hay a donde apuntar.
        return;
    }

    // Verde: el doble de dano y la mitad de velocidad que la azul.
    const ProjectileType chosen =
            (gen() % 2 == 0) ? ProjectileType::BLUE_FLAME : ProjectileType::GREEN_FLAME;
    // La cuenta va en 32 bits y se satura: con un damage grande del .toml, el doble
    // no entra en uint16_t y daria la vuelta.
    const uint32_t doubled = static_cast<uint32_t>(damage) * 2;
    const uint32_t max_damage = std::numeric_limits<uint16_t>::max();
    const uint16_t flame_dmg = (chosen == ProjectileType::GREEN_FLAME) ?
                                       static_cast<uint16_t>(std::min(doubled, max_damage)) :
                                       damage;
    const float flame_spd =
            (chosen == ProjectileType::GREEN_FLAME) ? base_flame_speed * 0.5f : base_flame_speed;

    Projectile flame;
    flame.body = Body(position(), Hitbox(0.15f, 0.15f), get_zone_id());
    flame.direction = flame_dir;
    flame.speed = flame_spd;
    flame.damage = flame_dmg;
    flame.type = chosen;

    pending_projectile = flame;
    action_time_left = attack_cooldown;
    attack_time_left = std::min(attack_cooldown, 0.4f);
}
