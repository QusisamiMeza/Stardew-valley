#ifndef GAME_EVENTS_H
#define GAME_EVENTS_H

#include <cstdint>
#include <vector>

#include "../protocol_enums.h"

struct GameEvent {
    GameEventType type = GameEventType::SOIL_TILLED;
    uint32_t actor_id = 0;
    uint16_t zone_id = 0;
    uint16_t tile_x = 0;
    uint16_t tile_y = 0;
};

struct GameEvents {
    uint32_t tick = 0;
    std::vector<GameEvent> events;
};

#endif  // GAME_EVENTS_H
