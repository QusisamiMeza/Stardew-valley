#include "skeleton.h"

void Skeleton::on_death(std::vector<ItemDropped>& /*drops*/, std::mt19937& /*gen*/) {
    revive_timer = revive_delay;
}

void Skeleton::update_dead(float delta_time) {
    revive_timer -= delta_time;
    if (revive_timer > 0.0f) {
        return;
    }

    vitals.restore_full();
    set_position(spawn_point);
}
