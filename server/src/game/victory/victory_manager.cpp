#include "victory_manager.h"

VictoryManager::VictoryManager(const CommunityCenter& community_center, VictoryNotifier& notifier):
        community_center(community_center), notifier(notifier), victory_achieved(false) {}

void VictoryManager::check_victory() {
    if (victory_achieved) {
        return;
    }

    if (!community_center.is_completed()) {
        return;
    }

    victory_achieved = true;
    notifier.notify_victory();
}

void VictoryManager::notify_late_joiner(uint32_t client_id) {
    if (!has_won()) {
        return;
    }

    notifier.notify_player(client_id);
}

bool VictoryManager::has_won() const { return victory_achieved; }
