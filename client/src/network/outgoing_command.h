#ifndef OUTGOING_COMMAND_H
#define OUTGOING_COMMAND_H

#include <variant>

#include "messages/action.h"
#include "messages/chat_message.h"
#include "messages/cheat.h"
#include "messages/enable_multiplayer.h"
#include "messages/move_input.h"
// agregar struct de endDayOk (cuando se incluya en protocolo)
struct EndDayOk {};

using OutgoingCommand =
        std::variant<MoveInput, Action, EnableMultiplayer, ChatMessage, Cheat, EndDayOk>;

#endif
