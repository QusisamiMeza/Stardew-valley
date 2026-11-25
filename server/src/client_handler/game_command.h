#ifndef GAME_COMMAND_H
#define GAME_COMMAND_H

#include <string>
#include <variant>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages/action.h"
#include "../../../common/protocol/messages/chat_message.h"
#include "../../../common/protocol/messages/cheat.h"
#include "../../../common/protocol/messages/enable_multiplayer.h"
#include "../../../common/protocol/messages/end_day_ok.h"

#include "command.h"

// Evento interno (no viaja por la red): un Match lo encola cuando un cliente
// se desconecta, para que el game loop lo saque del mundo.
struct PlayerLeft {};

// Evento interno: el lobby ya reservo el lugar y le pide al game loop que
// incorpore al jugador al mundo.
struct PlayerJoinRequest {
    std::string username;
    std::string player_name;
    PlayerAppearance appearance{};
};

using GamePayload = std::variant<MoveInput, Action, PlayerLeft, ChatMessage, Cheat, EndDayOk,
                                 PlayerJoinRequest, EnableMultiplayer>;
using GameCommand = Command<GamePayload>;

#endif  // GAME_COMMAND_H
