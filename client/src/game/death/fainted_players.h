#ifndef FAINTED_PLAYERS_H
#define FAINTED_PLAYERS_H

#include <cstdint>
#include <unordered_set>

#include "messages/game_events.h"

class FaintedPlayers {
public:
    void apply(const GameEvents& events);
    bool contains(uint32_t player_id) const;

private:
    std::unordered_set<uint32_t> ids;
};

#endif  // FAINTED_PLAYERS_H
