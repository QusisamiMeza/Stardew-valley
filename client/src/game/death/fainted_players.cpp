#include "fainted_players.h"

void FaintedPlayers::apply(const GameEvents& events) {
    for (const GameEvent& event: events.events) {
        if (event.type == GameEventType::PLAYER_FAINTED) {
            ids.insert(event.actor_id);
        } else if (event.type == GameEventType::DAY_STARTED) {
            ids.clear();
        }
    }
}

bool FaintedPlayers::contains(uint32_t player_id) const { return ids.count(player_id) > 0; }
