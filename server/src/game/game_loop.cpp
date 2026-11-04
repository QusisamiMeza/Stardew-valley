#include "game_loop.h"

#include <chrono>
#include <cstddef>
#include <map>
#include <memory>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "game/social/chat_manager.h"
#include "persistence/save_repository.h"
#include "persistence/token_hash.h"

#include "game_limits.h"

constexpr auto TICK = std::chrono::milliseconds(62);

GameLoop::GameLoop(Queue<IncomingCommand>& input_queue, Map world_map, std::string match_code,
                   GameLoopDelegate& delegate, std::shared_ptr<SaveRepository> saves,
                   GameSave initial_save, GameConfig game_config):
        saves(std::move(saves)),
        metadata(std::move(initial_save)),
        pending_players(),
        config(std::move(game_config)),
        input_queue(input_queue),
        match_code(std::move(match_code)),
        delegate(delegate),
        current_tick(0),
        world(std::move(world_map), config),
        chat_manager(world, delegate),
        cheat_manager(world) {

    if (!metadata.farm_tiles.empty()) {
        world.restore_farm(metadata.farm_tiles);
    }

    for (auto& player_save: metadata.players) {
        pending_players.emplace(player_save.name, std::move(player_save));
    }
}

void GameLoop::persist_state() {
    if (!saves || !saves->is_enabled())
        return;
    try {
        saves->save(build_save());
    } catch (const std::exception& e) {
        std::cerr << "GameLoop: error guardando estado: " << e.what() << std::endl;
    }
}

GameSave GameLoop::build_save() const {
    GameSave save = metadata;
    save.game_name = match_code;
    save.farm_tiles = world.save_farm();

    std::vector<PlayerSave> active_players = world.save_players();
    std::map<std::string, PlayerSave> all_players = pending_players;
    for (auto& active: active_players) {
        all_players[active.name] = std::move(active);
    }

    save.players.clear();
    save.players.reserve(all_players.size());
    for (auto& [name, p_save]: all_players) {
        save.players.push_back(std::move(p_save));
    }

    return save;
}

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

        if (world.update(delta_seconds)) {
            // TODO: aca va el DAY_ENDED a todos y la espera del END_DAY_OK de
            // cada jugador conectado, que es lo que pide el enunciado. Por
            // ahora el dia siguiente arranca solo.
            world.advance_day();
        }

        WorldSnapshot snapshot;
        snapshot.current_tick = ++current_tick;
        snapshot.game_time_minutes = world.game_time_minutes();
        snapshot.current_day = world.current_day();
        snapshot.is_day_ending = world.is_day_ending();
        world.fill_snapshot(snapshot);

        delegate.broadcast(snapshot);

        next_tick += TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }

    persist_state();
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
    const Player* p = world.player(client_id);
    if (p) {
        pending_players[p->name()] = p->to_save();
        world.remove_player(client_id);
        persist_state();
    }
}

void GameLoop::apply_payload(uint32_t client_id, const ChatMessage& payload) {
    chat_manager.handle(client_id, payload);
}

void GameLoop::apply_payload(uint32_t client_id, const CreateGame& payload) {
    try_join(client_id, payload.player_name, payload.appearance, payload.token);
}

void GameLoop::apply_payload(uint32_t client_id, const JoinGame& payload) {
    if (payload.game_code != match_code) {
        delegate.respond_join(client_id, JoinStatus::GAME_NOT_FOUND, "");
        return;
    }

    try_join(client_id, payload.player_name, payload.appearance, payload.token);
}

void GameLoop::apply_payload(uint32_t, const EndDayOk&) { persist_state(); }

void GameLoop::apply_payload(uint32_t, const ListWorlds&) {}
void GameLoop::apply_payload(uint32_t, const ListGames&) {}

void GameLoop::try_join(uint32_t client_id, const std::string& player_name,
                        const PlayerAppearance& appearance, const std::string& token) {
    if (player_name.empty() || player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        delegate.respond_join(client_id, JoinStatus::INVALID_NAME, "");
        return;
    }

    if (world.has_player(client_id)) {
        delegate.respond_join(client_id, JoinStatus::SUCCESS, player_name,
                              compute_token_hash(token));
        send_inventory_to(client_id);
        return;
    }

    if (world.player_count() >= config.max_players) {
        delegate.respond_join(client_id, JoinStatus::GAME_FULL, "");
        return;
    }

    if (world.has_player_name(player_name)) {
        delegate.respond_join(client_id, JoinStatus::INVALID_NAME, "");
        return;
    }

    std::string token_hash = compute_token_hash(token);
    bool added = false;
    auto it_pending = pending_players.find(player_name);

    if (it_pending != pending_players.end()) {
        if (it_pending->second.token_hash != token_hash) {
            delegate.respond_join(client_id, JoinStatus::INVALID_NAME, "");
            return;
        }
        added = world.add_restored_player(client_id, it_pending->second);
        if (added) {
            pending_players.erase(it_pending);
        }
    } else {
        added = world.add_player(client_id, player_name, appearance, token_hash);
    }

    if (!added) {
        delegate.respond_join(client_id, JoinStatus::GAME_FULL, "");
        return;
    }

    delegate.respond_join(client_id, JoinStatus::SUCCESS, player_name, token_hash);
    send_inventory_to(client_id);
    persist_state();
}

void GameLoop::send_inventory_to(uint32_t client_id) {
    const Player* player = world.player(client_id);
    if (player == nullptr) {
        return;
    }

    delegate.send_inventory(client_id, player->to_inventory());
}
