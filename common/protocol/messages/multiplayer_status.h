#ifndef MULTIPLAYER_STATUS_H
#define MULTIPLAYER_STATUS_H

#include <string>

#include "../protocol_enums.h"

struct MultiplayerStatus {
    JoinStatus status = JoinStatus::SUCCESS;
    std::string invite_code;
};

#endif  // MULTIPLAYER_STATUS_H
