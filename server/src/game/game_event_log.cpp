#include "game_event_log.h"

#include <utility>
#include <vector>

void GameEventLog::record(const GameEvent& event) { events.push_back(event); }

std::vector<GameEvent> GameEventLog::take() {
    std::vector<GameEvent> taken;
    taken.swap(events);
    return taken;
}
