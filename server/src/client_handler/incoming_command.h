#ifndef INCOMING_COMMAND_H
#define INCOMING_COMMAND_H

#include <cstdint>
#include <variant>

#include "../../../common/protocol/messages/action.h"
#include "../../../common/protocol/messages/chat_message.h"
#include "../../../common/protocol/messages/cheat.h"
#include "../../../common/protocol/messages/create_game.h"
#include "../../../common/protocol/messages/game_info.h"
#include "../../../common/protocol/messages/join_game.h"
#include "../../../common/protocol/messages/move_input.h"
#include "../../../common/protocol/messages/world_info.h"


// Evento interno (no viaja por la red): un Match lo encola cuando un cliente
// se desconecta, para que el game loop lo saque del mundo.
struct PlayerLeft {};

struct EndDayOk {};

struct IncomingCommand {
    uint32_t client_id = 0;
    std::variant<MoveInput, Action, PlayerLeft, CreateGame, JoinGame, ChatMessage, Cheat,
                 ListWorlds, ListGames, EndDayOk>
            payload;
};

#endif  // INCOMING_COMMAND_H
