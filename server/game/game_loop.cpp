#include "game_loop.h"

#include <chrono>
#include <thread>
#include <utility>

GameLoop::GameLoop(Queue<IncomingCommand>& input_queue,
                   std::function<void(const WorldSnapshot&)> deliver,
                   std::function<void()> on_tick):
        input_queue(input_queue),
        deliver(std::move(deliver)),
        on_tick(std::move(on_tick)),
        current_tick(0) {}

void GameLoop::run() {
    constexpr auto TICK = std::chrono::milliseconds(16);  // ~60 Hz, duration: "16 ms"

    auto next_tick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        // Correr la logica periodica de la partida en CADA tick, haya o no
        // comandos: no depende del deliver (p. ej. el reaping de clientes
        // desconectados).
        on_tick();

        // Vaciar TODOS los comandos acumulados en este tick: si solo se
        // procesara uno, con N jugadores la queue creceria y el lag se
        // acumularia entre ticks.
        IncomingCommand command;
        bool processed = false;
        try {
            while (input_queue.try_pop(command)) {
                // TODO: aplicar comando al mundo segun su tipo, por ejemplo:
                // if (auto* move = std::get_if<MoveInput>(&command.payload))
                //     world.apply_move(command.client_id, *move);
                (void)command;
                processed = true;
            }
        } catch (const ClosedQueue&) {
            break;
        }

        // TODO: con la logica real, el snapshot se emite SIEMPRE (cada tick),
        // no solo cuando hay comandos, porque el mundo evoluciona
        // independientemente de los inputs (NPCs, cultivos, reloj).
        if (processed) {
            WorldSnapshot snapshot;
            snapshot.current_tick = ++current_tick;
            snapshot.game_time_minutes = 0;
            snapshot.current_day = 1;
            snapshot.is_day_ending = false;

            deliver(snapshot);
        }

        next_tick += TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}
