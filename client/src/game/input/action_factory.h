#ifndef ACTION_FACTORY_H
#define ACTION_FACTORY_H

#include <cstdint>

#include "../render/world_point.h"
#include "messages/action.h"

class ActionFactory {
public:
    static Action use_tool(const WorldPoint& target);
    static Action interact(const WorldPoint& target);
    static Action select_slot(uint8_t slot);
    static Action give_gift(uint8_t slot, uint32_t target_player_id);
    // type: DEPOSIT_ITEM o WITHDRAW_ITEM
    static Action transfer(ActionType type, const WorldPoint& chest, uint8_t slot);
};

#endif  // ACTION_FACTORY_H
