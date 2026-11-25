#include "game/day_end_vote.h"

void DayEndVote::confirm(uint32_t client_id) { confirmed.insert(client_id); }

bool DayEndVote::all_confirmed(const PlayerRegistry& players) const {
    const auto& current = players.all();
    if (current.empty()) {
        return false;
    }

    // cppcheck-suppress useStlAlgorithm
    for (const auto& entry: current) {
        if (confirmed.count(entry.first) == 0) {
            return false;
        }
    }
    return true;
}

void DayEndVote::clear() { confirmed.clear(); }
