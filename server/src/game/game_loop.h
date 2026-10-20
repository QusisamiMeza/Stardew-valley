#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <cstdint>
#include <functional>
#include <utility>

#include "../../../common/queue.h"
#include "../../../common/thread.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../client_handler/incoming_command.h"
#include "world.h"

// Unico escritor del estado del juego de una partida. Vacía la queue compartida
// de comandos con try_pop (no bloqueante, para no perder el tick), aplica
// todos los comandos acumulados y entrega UN nuevo estado por tick a todos
// los clientes de la partida.
//
// Aplica los comandos al World, lo avanza un paso fijo por tick y emite el
// snapshot en CADA tick (el mundo evoluciona aunque no lleguen inputs).
class GameLoop : public Thread {
public:
    GameLoop(Queue<IncomingCommand>& input_queue,
             std::function<void(const WorldSnapshot&)> deliver,
             std::function<void()> on_tick);

    virtual void run() override;

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;

private:
    void apply(const IncomingCommand& command);

    Queue<IncomingCommand>& input_queue;
    std::function<void(const WorldSnapshot&)> deliver;
    std::function<void()> on_tick;
    uint32_t current_tick;
    World world;
};

#endif // GAME_LOOP_H
