#ifndef SERVER_MESSAGE_H
#define SERVER_MESSAGE_H

#include <variant>

#include "../../../common/protocol/messages/chat_message.h"
#include "../../../common/protocol/messages/inventory.h"
#include "../../../common/protocol/messages/join_response.h"
#include "../../../common/protocol/messages/world_snapshot.h"

// Todo lo que el game loop le manda a un cliente puntual por su queue de
// salida. Es un variant: agregar un evento nuevo (mapa, chat, inventario) es
// sumarle una alternativa, sin tocar el Sender.
using ServerMessage = std::variant<WorldSnapshot, JoinResponse, Inventory, ChatMessage>;

#endif  // SERVER_MESSAGE_H
