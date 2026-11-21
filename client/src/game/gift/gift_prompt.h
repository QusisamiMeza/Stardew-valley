#ifndef GIFT_PROMPT_H
#define GIFT_PROMPT_H

#include <cstdint>
#include <optional>
#include <vector>

#include "game_types.h"

// Estado del modo regalo
class GiftPrompt {
public:
    void open(uint32_t target_id);
    void close();
    bool is_active() const;
    std::optional<uint32_t> target() const;
    bool close_if_target_left(const std::vector<PlayerSnapshot>& players, uint16_t zone_id);

private:
    std::optional<uint32_t> target_id;
};

#endif  // GIFT_PROMPT_H
