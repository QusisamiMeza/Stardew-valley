#ifndef COMMAND_H
#define COMMAND_H

#include <cstdint>


template <typename Payload>
struct Command {
    uint32_t client_id = 0;
    Payload payload;
};

#endif  // COMMAND_H
