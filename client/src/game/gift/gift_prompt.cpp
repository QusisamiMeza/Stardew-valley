#include "gift_prompt.h"

#include <algorithm>

void GiftPrompt::open(uint32_t target_id) { this->target_id = target_id; }

void GiftPrompt::close() { target_id.reset(); }

bool GiftPrompt::is_active() const { return target_id.has_value(); }

std::optional<uint32_t> GiftPrompt::target() const { return target_id; }

bool GiftPrompt::close_if_target_left(const std::vector<PlayerSnapshot>& players,
                                      uint16_t zone_id) {
    if (!target_id) {
        return false;
    }
    const bool still_here = std::any_of(
            players.begin(), players.end(), [this, zone_id](const PlayerSnapshot& player) {
                return player.player_id == *target_id && player.zone_id == zone_id;
            });
    if (still_here) {
        return false;
    }
    close();
    return true;
}
