#include "local_player.h"

#include <algorithm>

LocalPlayer::LocalPlayer(uint32_t id): player_id(id) {}

uint32_t LocalPlayer::id() const { return player_id; }

bool LocalPlayer::is(uint32_t other_id) const { return other_id == player_id; }

std::optional<PlayerSnapshot> LocalPlayer::find_in(const WorldSnapshot& snapshot) const {
    const auto it =
            std::find_if(snapshot.players.begin(), snapshot.players.end(),
                         [this](const PlayerSnapshot& player) { return is(player.player_id); });
    if (it == snapshot.players.end()) {
        return std::nullopt;
    }
    return *it;
}
