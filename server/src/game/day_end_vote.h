#ifndef DAY_END_VOTE_H
#define DAY_END_VOTE_H

#include <cstdint>
#include <unordered_set>

#include "player_registry.h"

class DayEndVote {
public:
    void confirm(uint32_t client_id);
    bool all_confirmed(const PlayerRegistry& players) const;
    void clear();

private:
    std::unordered_set<uint32_t> confirmed;
};

#endif
