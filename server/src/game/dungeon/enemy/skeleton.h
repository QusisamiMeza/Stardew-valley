#ifndef SKELETON_H
#define SKELETON_H

#include <cstdint>
#include <vector>

#include "enemy.h"
class Skeleton: public Enemy {
public:
    Skeleton(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, Position start,
             const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level, EnemyType::SKELETON, start, stats),
            spawn_point(start),
            revive_delay(stats.revive_delay) {}

protected:
    // Arranca la cuenta para revivir.
    void on_death(std::vector<ItemDropped>& drops, std::mt19937& gen) override;

    void update_dead(float delta_time) override;

private:
    // Donde revive: su punto de spawn y no donde cayo, asi no reaparece encima
    // del jugador que lo mato.
    Position spawn_point;

    float revive_delay;
    float revive_timer = 0.0f;
};

#endif  // SKELETON_H
