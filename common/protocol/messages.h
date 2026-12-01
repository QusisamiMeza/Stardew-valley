#ifndef MESSAGES_H
#define MESSAGES_H

#include "../game_types.h"  // tipos de dominio (Direction, MoveInput, ...)
#include "messages/action.h"
#include "messages/animal_snapshot.h"
#include "messages/chat_message.h"
#include "messages/cheat.h"
#include "messages/chest_contents.h"
#include "messages/community_center_status.h"
#include "messages/create_game.h"
#include "messages/dropped_item_snapshot.h"
#include "messages/enable_multiplayer.h"
#include "messages/end_day_ok.h"
#include "messages/enemy_snapshot.h"
#include "messages/game_events.h"
#include "messages/game_info.h"
#include "messages/inventory.h"
#include "messages/join_game.h"
#include "messages/join_response.h"
#include "messages/mineral_snapshot.h"
#include "messages/move_input.h"
#include "messages/multiplayer_status.h"
#include "messages/player_snapshot.h"
#include "messages/projectile_snapshot.h"
#include "messages/tile_crop_snapshot.h"
#include "messages/trap_snapshot.h"
#include "messages/world_info.h"
#include "messages/world_object_snapshot.h"
#include "messages/world_snapshot.h"

#include "protocol_enums.h"

#endif  // MESSAGES_H
