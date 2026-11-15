#include "orc.h"

#include <random>

void Orc::on_death(std::vector<ItemDropped>& drops, std::mt19937& gen) {
    std::uniform_int_distribution<int> chance_dist(1, 100);
    if (chance_dist(gen) <= 20) {
        drops.push_back(ItemDropped{
                ItemType::SILVER, 1,
                TilePos(static_cast<uint16_t>(body.pos.x), static_cast<uint16_t>(body.pos.y))});
    }
}
