#ifndef LOBBY_COMMAND_H
#define LOBBY_COMMAND_H

#include <variant>

#include "../../../common/protocol/messages/create_game.h"
#include "../../../common/protocol/messages/game_info.h"
#include "../../../common/protocol/messages/join_game.h"
#include "../../../common/protocol/messages/world_info.h"

#include "command.h"

using LobbyPayload = std::variant<CreateGame, JoinGame, ListWorlds, ListGames>;
using LobbyCommand = Command<LobbyPayload>;

#endif  // LOBBY_COMMAND_H
