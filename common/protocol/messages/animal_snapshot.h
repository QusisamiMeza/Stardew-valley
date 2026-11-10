#ifndef ANIMAL_SNAPSHOT_H
#define ANIMAL_SNAPSHOT_H

#include <cstdint>

#include "../protocol_enums.h"

struct AnimalSnapshot {
    uint32_t animal_id = 0;
    AnimalType type = AnimalType::NONE;
    float pos_x = 0.0f;
    float pos_y = 0.0f;
    bool is_ready = false;
};

#endif  // ANIMAL_SNAPSHOT_H

