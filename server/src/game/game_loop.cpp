#include "game_loop.h"

#include <chrono>
#include <cstddef>
#include <thread>
#include <utility>
#include <variant>

#include "game/social/chat_manager.h"

#include "game_limits.h"

constexpr auto TICK = std::chrono::milliseconds(62);

GameLoop::GameLoop(Queue<IncomingCommand>& input_queue, Map world_map, std::string match_code,
                   GameLoopDelegate& delegate):
        input_queue(input_queue),
        match_code(std::move(match_code)),
        delegate(delegate),
        current_tick(0),
        world(std::move(world_map)),
        chat_manager(world, delegate),
        cheat_manager(world) {}

void GameLoop::run() {
    const float delta_seconds = std::chrono::duration<float>(TICK).count();

    auto next_tick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        delegate.on_tick();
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

        delegate.broadcast(snapshot);

        next_tick += TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}

void GameLoop::apply(const IncomingCommand& command) {
    std::visit([this, &command](const auto& payload) { apply_payload(command.client_id, payload); },
               command.payload);
}

void GameLoop::apply_payload(uint32_t client_id, const MoveInput& payload) {
    world.apply_command(client_id, payload);
}

void GameLoop::apply_payload(uint32_t client_id, const Action& payload) {
    world.apply_action(client_id, payload);
}

void GameLoop::apply_payload(uint32_t client_id, const Cheat& payload) {
    cheat_manager.handle(client_id, payload);
}

void GameLoop::apply_payload(uint32_t client_id, const PlayerLeft&) {
    world.remove_player(client_id);
}

void GameLoop::apply_payload(uint32_t client_id, const ChatMessage& payload) {
    chat_manager.handle(client_id, payload);
}

void GameLoop::apply_payload(uint32_t client_id, const CreateGame& payload) {
    try_join(client_id, payload.player_name, payload.appearance);
}

void GameLoop::apply_payload(uint32_t client_id, const JoinGame& payload) {
    if (payload.game_code != match_code) {
        delegate.respond_join(client_id, JoinStatus::GAME_NOT_FOUND, "");
        return;
    }

    try_join(client_id, payload.player_name, payload.appearance);
}

void GameLoop::try_join(uint32_t client_id, const std::string& player_name,
                        const PlayerAppearance& appearance) {
    if (player_name.empty() || player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        delegate.respond_join(client_id, JoinStatus::INVALID_NAME, "");
        return;
    }

    if (world.has_player(client_id)) {
        delegate.respond_join(client_id, JoinStatus::SUCCESS, player_name);
        send_inventory_to(client_id);
        return;
    }

    if (world.player_count() >= MAX_PLAYERS_PER_MATCH) {
        delegate.respond_join(client_id, JoinStatus::GAME_FULL, "");
        return;
    }

    if (world.has_player_name(player_name)) {
        delegate.respond_join(client_id, JoinStatus::INVALID_NAME, "");
        return;
    }

    world.add_player(client_id, player_name, appearance);
    delegate.respond_join(client_id, JoinStatus::SUCCESS, player_name);
    // Recien ahora tiene las herramientas iniciales en los slots.
    send_inventory_to(client_id);
}

void GameLoop::send_inventory_to(uint32_t client_id) {
    const Player* player = world.player(client_id);
    if (player == nullptr) {
        return;
    }

    delegate.send_inventory(client_id, player->to_inventory());
}
