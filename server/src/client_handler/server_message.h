#ifndef SERVER_MESSAGE_H
#define SERVER_MESSAGE_H

#include <variant>

#include "../../../common/protocol/messages/chat_message.h"
#include "../../../common/protocol/messages/chest_contents.h"
#include "../../../common/protocol/messages/community_center_status.h"
#include "../../../common/protocol/messages/game_events.h"
#include "../../../common/protocol/messages/game_info.h"
#include "../../../common/protocol/messages/inventory.h"
#include "../../../common/protocol/messages/join_response.h"
#include "../../../common/protocol/messages/multiplayer_status.h"
#include "../../../common/protocol/messages/world_info.h"
#include "../../../common/protocol/messages/world_snapshot.h"

// Todo lo que el game loop le manda a un cliente puntual por su queue de
// salida. Es un variant: agregar un evento nuevo (mapa, chat, inventario) es
// sumarle una alternativa, sin tocar el Sender.
using ServerMessage =
        std::variant<JoinResponse, WorldSnapshot, ChatMessage, Inventory, ChestContents, WorldList,
                     GameList, MultiplayerStatus, GameEvents, CommunityCenterStatus>;

#endif  // SERVER_MESSAGE_H
