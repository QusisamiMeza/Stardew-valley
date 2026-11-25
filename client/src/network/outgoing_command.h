#ifndef OUTGOING_COMMAND_H
#define OUTGOING_COMMAND_H

#include <variant>

#include "messages/action.h"
#include "messages/chat_message.h"
#include "messages/cheat.h"
#include "messages/enable_multiplayer.h"
#include "messages/end_day_ok.h"
#include "messages/move_input.h"
using OutgoingCommand =
        std::variant<MoveInput, Action, EnableMultiplayer, ChatMessage, Cheat, EndDayOk>;

#endif
