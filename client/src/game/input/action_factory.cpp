#include "action_factory.h"

Action ActionFactory::use_tool(const WorldPoint& target) {
    return Action{.type = ActionType::USE_TOOL,
                  .target_x = target.x,
                  .target_y = target.y,
                  .target_entity_id = 0,
                  .item_slot = 0};
}

Action ActionFactory::interact(const WorldPoint& target) {
    return Action{.type = ActionType::INTERACT,
                  .target_x = target.x,
                  .target_y = target.y,
                  .target_entity_id = 0,
                  .item_slot = 0};
}

Action ActionFactory::select_slot(uint8_t slot) {
    return Action{.type = ActionType::SELECT_SLOT,
                  .target_x = 0.0f,
                  .target_y = 0.0f,
                  .target_entity_id = 0,
                  .item_slot = slot};
}

Action ActionFactory::give_gift(uint8_t slot, uint32_t target_player_id) {
    return Action{.type = ActionType::GIVE_GIFT,
                  .target_x = 0.0f,
                  .target_y = 0.0f,
                  .target_entity_id = target_player_id,
                  .item_slot = slot};
}

Action ActionFactory::transfer(ActionType type, const WorldPoint& chest, uint8_t slot) {
    return Action{.type = type,
                  .target_x = chest.x,
                  .target_y = chest.y,
                  .target_entity_id = 0,
                  .item_slot = slot};
}
