#include "game_loop.h"

#include <chrono>
#include <thread>
#include <utility>

namespace {
constexpr float MAP_WIDTH = 50.0f;   // tiles
constexpr float MAP_HEIGHT = 50.0f;  // tiles
constexpr auto TICK = std::chrono::milliseconds(16);  // ~60 Hz
}  // namespace

GameLoop::GameLoop(Queue<IncomingCommand>& input_queue,
                   std::function<void(const WorldSnapshot&)> deliver,
                   std::function<void()> on_tick):
        input_queue(input_queue),
        deliver(std::move(deliver)),
        on_tick(std::move(on_tick)),
        current_tick(0),
        world(MAP_WIDTH, MAP_HEIGHT) {}

void GameLoop::run() {
    const float delta_seconds = std::chrono::duration<float>(TICK).count();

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
        try {
            while (input_queue.try_pop(command)) {
                apply(command);
            }
        } catch (const ClosedQueue&) {
            break;
        }

        world.update(delta_seconds);

        WorldSnapshot snapshot;
        snapshot.current_tick = ++current_tick;
        snapshot.game_time_minutes = 0;
        snapshot.current_day = 1;
        snapshot.is_day_ending = false;
        world.fill_snapshot(snapshot);

        deliver(snapshot);

        next_tick += TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}

void GameLoop::apply(const IncomingCommand& command) {
    if (const auto* move = std::get_if<MoveInput>(&command.payload)) {
        world.apply_command(command.client_id, *move);
    } else if (std::holds_alternative<PlayerJoined>(command.payload)) {
        world.add_player(command.client_id, Position(MAP_WIDTH / 2, MAP_HEIGHT / 2));
    } else if (std::holds_alternative<PlayerLeft>(command.payload)) {
        world.remove_player(command.client_id);
    }
}
