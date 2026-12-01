#ifndef ACTION_FACTORY_H
#define ACTION_FACTORY_H

#include <cstdint>

#include "../render/world_point.h"
#include "messages/action.h"

class ActionFactory {
public:
    // Usar la herramienta equipada en target
    static Action use_tool(const WorldPoint& target);
    // Interactuar con lo que haya en target
    static Action interact(const WorldPoint& target);
    // Equipar el casillero slot del inventario
    static Action select_slot(uint8_t slot);
    // Regalar el item de slot al jugador target_player_id
    static Action give_gift(uint8_t slot, uint32_t target_player_id);
    // Mover un item entre inventario y cofre, type es DEPOSIT_ITEM o WITHDRAW_ITEM
    static Action transfer(ActionType type, const WorldPoint& chest, uint8_t slot);
};

#endif  // ACTION_FACTORY_H
