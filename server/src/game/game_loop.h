#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <cstdint>
#include <string>
#include <utility>

#include "../../../common/queue.h"
#include "../../../common/thread.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../client_handler/incoming_command.h"
#include "game_loop_delegate.h"
#include "world.h"

// Unico escritor del estado del juego de una partida. Vacia la queue compartida
// de comandos con try_pop (no bloqueante, para no perder el tick), aplica
// todos los comandos acumulados y entrega UN nuevo estado por tick a todos
// los clientes unidos a la partida.

class GameLoop : public Thread {
public:
    GameLoop(Queue<IncomingCommand>& input_queue, Map world_map, std::string match_code, GameLoopDelegate& delegate);

    virtual void run() override;

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;

private:
    // Un overload por tipo de comando.
    void apply(const IncomingCommand& command);
    void apply_payload(uint32_t client_id, const CreateGame& payload);
    void apply_payload(uint32_t client_id, const JoinGame& payload);
    void apply_payload(uint32_t client_id, const MoveInput& payload);
    void apply_payload(uint32_t client_id, const PlayerLeft& payload);
    // Validacion comun de CREATE/JOIN: decide el JoinStatus y, si es SUCCESS, mete al jugador en el mundo.
    void try_join(uint32_t client_id, const std::string& player_name);

    Queue<IncomingCommand>& input_queue;
    std::string match_code;
    // Referencia prestada (no ownership): la posee el Match, que sobrevive al
    // loop (lo para y lo une antes de destruirse).
    GameLoopDelegate& delegate;
    uint32_t current_tick;
    World world;
};

#endif  // GAME_LOOP_H
