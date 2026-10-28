#ifndef JOIN_RESPONSE_H
#define JOIN_RESPONSE_H

#include <cstdint>
#include <string>

#include "../protocol_enums.h"

struct JoinResponse {
    JoinStatus status = JoinStatus::SUCCESS;
    uint32_t assigned_player_id = 0;
    std::string game_code;
    std::string map_name;
};

#endif  // JOIN_RESPONSE_H
