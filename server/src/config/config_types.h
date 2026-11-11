#ifndef CONFIG_TYPES_H
#define CONFIG_TYPES_H

#include <cstdint>

enum class DaySpeed : uint8_t { SLOW = 0, MEDIUM, FAST };

// Parametros de un tipo de enemigo. Los defaults por tipo los pone
// CombatConfig; estos son el fallback de un tipo sin configurar.
struct EnemyConfig {
    uint16_t life = 1;
    uint16_t damage = 1;
    float speed = 2.0f;
    float attack_reach = 1.0f;
    float aggro_range = 6.0f;
    float attack_cooldown = 1.0f;
    float revive_delay = 10.0f;
    float projectile_speed = 0.0f;
    // Cuanto mejora su habilidad especial. Hoy solo lo usa el vampiro: la
    // vampira la velocidad y el vampiro el dano.
    float special_multiplier = 1.0f;
    uint16_t min_room_level = 1;
    uint8_t group_min = 1;
    uint8_t group_max = 1;
};

struct ItemPrices {
    uint32_t buy = 0;
    uint32_t sell = 0;
};

#endif  // CONFIG_TYPES_H
