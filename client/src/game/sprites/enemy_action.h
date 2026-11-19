#ifndef ENEMY_ACTION_H
#define ENEMY_ACTION_H

#include <cstdint>

// Provisorio del cliente. Cuando agregue la acción al snapshot, se reemplaza.
enum class EnemyAction : uint8_t { IDLE, WALK, ATTACK, HURT, DEATH };

#endif
