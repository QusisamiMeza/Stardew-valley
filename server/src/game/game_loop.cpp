#include "game_loop.h"

#include <chrono>
#include <cstddef>
#include <iostream>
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
                   GameSave initial_save):
        input_queue(input_queue),
        match_code(std::move(match_code)),
        delegate(delegate),
        current_tick(0),
        world(std::move(world_map)),
        chat_manager(world, delegate),
        cheat_manager(world),
        saves(std::move(saves)),
        metadata(std::move(initial_save)),
        pending_players() {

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
                try {
                    apply(command);
                } catch (const std::exception& err) {
                    std::cerr << "GameLoop " << match_code
                              << ": error procesando el comando del cliente " << command.client_id
                              << ": " << err.what() << "\n";
                } catch (...) {
                    std::cerr << "GameLoop " << match_code
                              << ": error desconocido procesando un comando\n";
                }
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
        std::cerr << "GameLoop: join rechazado para cliente " << client_id << ": pidio '"
                  << payload.game_code << "' pero la partida es '" << match_code << "'\n";
        delegate.respond_join(client_id, JoinStatus::GAME_NOT_FOUND, "");
        return;
    }

    try_join(client_id, payload.player_name, payload.appearance, payload.token);
}

void GameLoop::apply_payload(uint32_t, const EndDayOk&) { persist_state(); }

void GameLoop::apply_payload(uint32_t client_id, const ListWorlds&) {
    std::cerr << "GameLoop " << match_code << ": ListWorlds del cliente " << client_id
              << " ignorado (esta dentro de una partida)\n";
}

void GameLoop::apply_payload(uint32_t client_id, const ListGames&) {
    std::cerr << "GameLoop " << match_code << ": ListGames del cliente " << client_id
              << " ignorado (esta dentro de una partida)\n";
}

JoinStatus GameLoop::validate_join(const std::string& player_name,
                                   const std::string& token_hash) const {
    if (player_name.empty() || player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        return JoinStatus::INVALID_NAME;
    }
    if (world.player_count() >= MAX_PLAYERS_PER_MATCH) {
        return JoinStatus::GAME_FULL;
    }
    if (world.has_player_name(player_name)) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }
    auto it = pending_players.find(player_name);
    if (it != pending_players.end() && it->second.token_hash != token_hash) {
        return JoinStatus::NOT_AUTHORIZED;
    }
    return JoinStatus::SUCCESS;
}

bool GameLoop::spawn_player(uint32_t client_id, const std::string& player_name,
                            const PlayerAppearance& appearance, const std::string& token_hash) {
    auto it = pending_players.find(player_name);
    if (it == pending_players.end()) {
        return world.add_player(client_id, player_name, appearance, token_hash);
    }

    if (!world.add_restored_player(client_id, it->second)) {
        return false;
    }
    pending_players.erase(it);
    return true;
}

void GameLoop::try_join(uint32_t client_id, const std::string& player_name,
                        const PlayerAppearance& appearance, const std::string& token) {
    const std::string token_hash = compute_token_hash(token);

    const JoinStatus status = validate_join(player_name, token_hash);
    if (status != JoinStatus::SUCCESS) {
        delegate.respond_join(client_id, status, "");
        return;
    }

    if (!spawn_player(client_id, player_name, appearance, token_hash)) {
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
