#ifndef VICTORY_MANAGER_H
#define VICTORY_MANAGER_H

#include <cstdint>

#include "../town/community_center.h"

#include "victory_notifier.h"

class VictoryManager {
public:
    VictoryManager(const CommunityCenter& community_center, VictoryNotifier& notifier);
    ~VictoryManager() = default;

    void check_victory();
    void notify_late_joiner(uint32_t client_id);
    bool has_won() const;

    VictoryManager(const VictoryManager&) = delete;
    VictoryManager& operator=(const VictoryManager&) = delete;

private:
    const CommunityCenter& community_center;
    VictoryNotifier& notifier;
    bool victory_achieved;
};

#endif  // VICTORY_MANAGER_H
