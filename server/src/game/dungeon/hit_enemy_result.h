#ifndef HIT_ENEMY_RESULT_H
#define HIT_ENEMY_RESULT_H

#include <optional>

#include "enemy/enemy.h"

struct HitEnemyResult {
    bool hit_occurred = false;
    std::optional<DeathEvent> death_event = std::nullopt;
};

#endif  // HIT_ENEMY_RESULT_H
