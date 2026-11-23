#ifndef VICTORY_MANAGER_H
#define VICTORY_MANAGER_H

#include "../game_event_log.h"
#include "../town/community_center.h"

class VictoryManager {
public:
    VictoryManager(const CommunityCenter& community_center, GameEventLog& event_log);
    ~VictoryManager() = default;

    void check_victory();
    bool has_won() const;

    VictoryManager(const VictoryManager&) = delete;
    VictoryManager& operator=(const VictoryManager&) = delete;

private:
    const CommunityCenter& community_center;
    GameEventLog& event_log;
    bool victory_achieved;
};

#endif  // VICTORY_MANAGER_H
