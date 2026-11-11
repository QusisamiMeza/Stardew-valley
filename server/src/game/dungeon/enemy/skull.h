#ifndef SKULL_H
#define SKULL_H

#include <cstdint>

#include "enemy.h"

// TODO: Pasar a protocolo
enum class FlameType { BLUE, GREEN };

struct FlameProjectile {
    Position origin = Position();
    Position direction = Position();
    float speed = 0.0f;
    uint16_t damage = 0;
    FlameType type = FlameType::BLUE;
};

class Skull: public Enemy {
public:
    Skull(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, Position start,
          const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level, EnemyType::SKULL, start, stats),
            base_flame_speed(stats.projectile_speed) {}

    // No puede ser asesinada: descarta el daño.
    void take_damage(uint16_t /*amount*/, uint32_t /*player_id*/) override {}

    // El GameLoop consulta si la calavera disparo una llama en este tick.
    bool pop_pending_flame(FlameProjectile& out_flame);

protected:
    // Dispara en vez de pegar: no deja golpe cuerpo a cuerpo pendiente.
    void perform_attack() override;

private:
    float base_flame_speed;
    bool has_pending_flame = false;
    FlameProjectile pending_flame;
};

#endif  // SKULL_H
