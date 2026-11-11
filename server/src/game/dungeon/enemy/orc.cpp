#include "orc.h"

#include <cstdlib>

// TODO: deberia usar el Rng del proyecto en vez de std::rand.
void Orc::on_death(std::vector<ItemDropped>& drops) {
    if ((std::rand() % 100) < 20) {
        drops.push_back(ItemDropped{
                ItemType::SILVER, 1,
                TilePos(static_cast<uint16_t>(body.pos.x), static_cast<uint16_t>(body.pos.y))});
    }
}
