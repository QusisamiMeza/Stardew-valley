#ifndef INCOMING_COMMAND_H
#define INCOMING_COMMAND_H

#include <cstdint>
#include <variant>

#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/protocol/messages/move_input.h"

// Struct que viaja por la queue compartida de entrada de una partida.
// Todos los threads recv de todos los clientes de la partida empujan aca, por lo
// que lleva el id del cliente emisor: el game loop lo usa para rutear la
// respuesta a la queue de salida correcta.
//
// `payload` es un variant: agregar un comando nuevo significa sumarle una
// alternativa aca, sin tocar los demas campos.
// Eventos internos del match (no vienen de la red): el cliente entro / salio.
// Viajan por la misma queue para que solo el game loop modifique el mundo.
struct PlayerJoined {};
struct PlayerLeft {};

struct IncomingCommand {
    uint32_t client_id;
    CommandType type;
    std::variant<MoveInput, PlayerJoined, PlayerLeft> payload;
};

#endif // INCOMING_COMMAND_H
