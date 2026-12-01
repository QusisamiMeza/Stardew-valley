#include "victory_manager.h"

VictoryManager::VictoryManager(const CommunityCenter& community_center, GameEventLog& event_log):
        community_center(community_center),
        event_log(event_log),
        victory_achieved(false) {}

void VictoryManager::check_victory() {
    if (victory_achieved) {
        return;
    }

    if (!community_center.is_completed()) {
        return;
    }

    victory_achieved = true;
    event_log.record(GameEvent{.type = GameEventType::GAME_WON});
}

bool VictoryManager::has_won() const { return victory_achieved; }
