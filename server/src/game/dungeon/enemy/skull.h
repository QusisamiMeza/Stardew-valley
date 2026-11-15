#ifndef SKULL_H
#define SKULL_H

#include <cstdint>

#include "enemy.h"

class Skull: public Enemy {
public:
    Skull(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, Position start,
          const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level, EnemyType::SKULL, start, stats),
            base_flame_speed(stats.projectile_speed) {}

    // No puede ser asesinada: descarta el daño.
    void take_damage(uint16_t /*amount*/, uint32_t /*player_id*/, std::mt19937& /*gen*/) override {}

protected:
    // Dispara en vez de pegar: deja un proyectil pendiente y no un golpe.
    void perform_attack(std::mt19937& gen) override;

private:
    float base_flame_speed;
};

#endif  // SKULL_H
