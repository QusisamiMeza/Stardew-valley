#ifndef OUTGOING_COMMAND_H
#define OUTGOING_COMMAND_H

#include <variant>

#include "messages/action.h"
#include "messages/move_input.h"

using OutgoingCommand = std::variant<MoveInput, Action>;

#endif
