#ifndef ORC_H
#define ORC_H

#include <cstdint>
#include <vector>

#include "enemy.h"
class Orc: public Enemy {
public:
    Orc(uint32_t enemy_id, uint32_t group_id, uint16_t room_level, Position start,
        const EnemyConfig& stats):
            Enemy(enemy_id, group_id, room_level, EnemyType::ORC, start, stats) {}

protected:
    void on_death(std::vector<ItemDropped>& drops, std::mt19937& gen) override;
};

#endif  // ORC_H
