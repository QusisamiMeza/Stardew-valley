#ifndef ENEMY_SNAPSHOT_H
#define ENEMY_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct EnemySnapshot {
    uint32_t enemy_id = 0;
    uint16_t zone_id = 0;
    EnemyType type = EnemyType::SKELETON;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    uint8_t health_percent = 0;
    Direction direction = Direction::DOWN;
    EnemyAction action = EnemyAction::NONE;
    EnemyState state = EnemyState::NONE;
};

#endif  // ENEMY_SNAPSHOT_H
