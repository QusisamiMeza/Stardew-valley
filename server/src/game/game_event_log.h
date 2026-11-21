#ifndef GAME_EVENT_LOG_H
#define GAME_EVENT_LOG_H

#include <vector>

#include "../../../common/protocol/messages/game_events.h"

class GameEventLog {
public:
    GameEventLog() = default;

    void record(const GameEvent& event);
    std::vector<GameEvent> take();

    GameEventLog(const GameEventLog&) = delete;
    GameEventLog& operator=(const GameEventLog&) = delete;

    GameEventLog(GameEventLog&&) noexcept = default;
    GameEventLog& operator=(GameEventLog&&) noexcept = default;

private:
    std::vector<GameEvent> events;
};

#endif  // GAME_EVENT_LOG_H
