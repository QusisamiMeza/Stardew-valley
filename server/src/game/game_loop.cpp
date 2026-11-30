#include "game_loop.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "game/social/chat_manager.h"
#include "game/town/community_center_status_mapper.h"
#include "persistence/save_repository.h"

#include "game_limits.h"

constexpr auto TICK = std::chrono::milliseconds(62);

GameLoop::GameLoop(Queue<GameCommand>& input_queue, Map world_map, std::string match_code,
                   GameLoopDelegate& delegate, std::shared_ptr<SaveRepository> saves,
                   GameSave initial_save, GameConfig game_config):
        persistence(std::move(saves)),
        metadata(std::move(initial_save)),
        pending_players(),
        config(std::move(game_config)),
        day_end_vote(),
        input_queue(input_queue),
        match_code(std::move(match_code)),
        delegate(delegate),
        current_tick(0),
        event_log(),
        world(std::move(world_map), event_log, config),
        cc_status_mapper(),
        chat_manager(world, delegate),
        cheat_manager(world),
        gift_manager(world, delegate, event_log),
        victory_manager(world.get_town().get_community_center(), event_log) {

    restore_world_from_save();
    initialize_pending_players();
}

void GameLoop::restore_world_from_save() {
    world.restore_day(metadata.current_day);
    world.restore_robin_page(metadata.robin_page);
    world.restore_market_bonus_state(metadata.market_bonus_active, metadata.market_bonus_pending);

    if (!metadata.farm_tiles.empty()) {
        world.restore_farm(metadata.farm_tiles);
    }

    if (!metadata.animals.empty()) {
        world.restore_animals(metadata.animals);
    }

    if (!metadata.chests.empty()) {
        world.restore_chests(metadata.chests);
    }

    if (!metadata.furniture.empty()) {
        world.restore_furniture(metadata.furniture);
    }

    if (!metadata.beds.empty()) {
        world.restore_beds(metadata.beds);
    }

    if (!metadata.bundles.empty()) {
        world.restore_bundles(metadata.bundles);
    }
}

void GameLoop::initialize_pending_players() {
    for (auto& player_save: metadata.players) {
        // cppcheck-suppress useStlAlgorithm
        pending_players.emplace(player_save.name, std::move(player_save));
    }
}

void GameLoop::run() {
    const float delta_seconds = std::chrono::duration<float>(TICK).count();

    auto next_tick = std::chrono::steady_clock::now();

    while (should_keep_running()) {
        delegate.on_tick();
        GameCommand command;

        try {
            while (input_queue.try_pop(command)) {
                try {
                    dispatch_command(command);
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

        if (delegate.connected_client_count() == 0) {
            next_tick += TICK;
            if (next_tick < std::chrono::steady_clock::now()) {
                next_tick = std::chrono::steady_clock::now();
            }
            std::this_thread::sleep_until(next_tick);
            continue;
        }

        const bool day_ending = world.is_day_ending();
        WorldUpdateResult result;
        if (!day_ending) {
            result = world.update(delta_seconds);
            gift_manager.update_distances();
            victory_manager.check_victory();

            if (result.combat_bundle_updated) {
                broadcast_community_center_status();
            }
        }

        if (world.is_day_ending() && day_end_vote.all_confirmed(world.get_players())) {
            advance_and_persist_day();
        }

        // Inventario diferido: se envía cuando la semilla se consumió a la
        // mitad de la animación, no en el tick del USE_TOOL.
        for (const uint32_t pid: result.inventory_changed_players) {
            send_inventory_to(pid);
        }

        WorldSnapshot snapshot;
        snapshot.current_tick = ++current_tick;
        snapshot.game_time_minutes = world.game_time_minutes();
        snapshot.current_day = world.current_day();
        snapshot.is_day_ending = world.is_day_ending();
        world.fill_snapshot(snapshot);

        delegate.broadcast(snapshot);
        broadcast_events();

        next_tick += TICK;
        if (next_tick < std::chrono::steady_clock::now()) {
            next_tick = std::chrono::steady_clock::now();
        }
        std::this_thread::sleep_until(next_tick);
    }
}

void GameLoop::advance_and_persist_day(int32_t days) {
    if (days <= 0) {
        return;
    }

    WorldDayReport report;
    for (int32_t i = 0; i < days; ++i) {
        report = world.advance_day();
        day_end_vote.clear();
        wake_absent_players();
    }

    // Evento global: no ocurre en una celda ni lo causa un jugador.
    event_log.record(GameEvent{.type = GameEventType::DAY_STARTED});
    if (report.animals.ready_cows > 0) {
        chat_manager.broadcast_system_info("Hay vacas listas para dar leche.");
    }
    if (report.animals.ready_hens > 0) {
        chat_manager.broadcast_system_info("Hay gallinas con huevos para recolectar.");
    }
    persistence.persist(metadata, world, pending_players, match_code);
}

void GameLoop::wake_absent_players() {
    for (const std::string& name: left_today) {
        const auto it = pending_players.find(name);
        if (it != pending_players.end()) {
            world.wake_absent_player(it->second);
        }
    }
    left_today.clear();
}

void GameLoop::broadcast_events() {
    std::vector<GameEvent> tick_events = event_log.take();
    if (tick_events.empty()) {
        return;
    }

    GameEvents events;
    events.tick = current_tick;
    events.events = std::move(tick_events);
    delegate.broadcast_events(events);
}

void GameLoop::dispatch_command(const GameCommand& command) {
    std::visit(
            [this, &command](const auto& payload) { handle_payload(command.client_id, payload); },
            command.payload);
}

void GameLoop::handle_payload(uint32_t client_id, const MoveInput& payload) {
    world.apply_move_input(client_id, payload);
}

void GameLoop::handle_payload(uint32_t client_id, const Action& payload) {
    if (world.is_day_ending()) {
        return;
    }

    if (payload.type == ActionType::GIVE_GIFT) {
        gift_manager.make_gift(client_id, payload.target_entity_id);
        return;
    }

    world.apply_action(client_id, payload);

    if (payload.type == ActionType::INTERACT) {
        try_greet_merchant(client_id, payload.target_x, payload.target_y);
        send_chest_contents_to(client_id, payload.target_x, payload.target_y);
    } else if (payload.type == ActionType::DEPOSIT_ITEM ||
               payload.type == ActionType::WITHDRAW_ITEM) {
        // Solo refresca el cofre de quien hizo la operacion: los demas
        // jugadores de la zona pueden no tenerlo abierto.
        send_chest_contents_to(client_id, payload.target_x, payload.target_y);
    }

    // USE_TOOL no envía inventario de forma inmediata: si consume una semilla,
    // lo hace de forma diferida (en update()) y el inventario se manda ahí.
    // INTERACT y SELECT_SLOT sí modifican el inventario al instante.
    if (payload.type != ActionType::USE_TOOL) {
        send_inventory_to(client_id);
    }
}

void GameLoop::send_chest_contents_to(uint32_t client_id, float target_x, float target_y) {
    const std::optional<ChestContents> contents =
            world.chest_contents_for(client_id, target_x, target_y);
    if (!contents.has_value()) {
        return;
    }

    delegate.send_chest_contents(client_id, *contents);
}

void GameLoop::try_greet_merchant(uint32_t client_id, float target_x, float target_y) {
    const Player* player = world.player(client_id);
    if (player == nullptr) {
        return;
    }

    if (!world.is_interaction_in_reach(client_id, target_x, target_y, INTERACTION_REACH)) {
        ChatMessage out{ChatMessageType::SYSTEM_INFO, "Servidor", "", "Estas demasiado lejos."};
        delegate.deliver_chat(client_id, out);
        return;
    }

    const Merchant* merchant =
            world.find_merchant_at(client_id, target_x, target_y, INTERACTION_REACH);
    if (merchant == nullptr) {
        return;
    }

    ChatMessage greeting_msg{ChatMessageType::NPC_COMMAND, merchant->get_name(), player->name(),
                             merchant->greeting()};
    delegate.deliver_chat(client_id, greeting_msg);
}

void GameLoop::handle_payload(uint32_t client_id, const Cheat& payload) {
    if (payload.type == CheatType::ADVANCE_DAY) {
        if (payload.value > 0) {
            advance_and_persist_day(std::min<int32_t>(payload.value, UINT8_MAX));
        }
        return;
    }

    cheat_manager.handle(client_id, payload);
    if (payload.type == CheatType::COMPLETE_BUNDLE ||
        payload.type == CheatType::COMPLETE_ALL_BUNDLES) {
        broadcast_community_center_status();
    }
}

void GameLoop::handle_payload(uint32_t client_id, const PlayerLeft&) {
    gift_manager.cancel_player_gifts(client_id);
    const Player* p = world.player(client_id);
    if (p) {
        pending_players[p->name()] = p->to_save();
        left_today.insert(p->name());
        world.remove_player(client_id);
    }
}

void GameLoop::handle_payload(uint32_t client_id, const ChatMessage& payload) {
    if (gift_manager.handle_command(client_id, payload.message)) {
        return;
    }
    chat_manager.handle(client_id, payload);
    // Los comandos de comerciante pueden agregar items (por ejemplo, comprar
    // semillas), asi que el inventario se reenvia despues de procesarlos.
    if (payload.type == ChatMessageType::NPC_COMMAND) {
        send_inventory_to(client_id);
    }
    if (payload.type == ChatMessageType::PUBLIC && payload.message.rfind("/donar", 0) == 0) {
        send_inventory_to(client_id);
        broadcast_community_center_status();
    }
}

void GameLoop::handle_payload(uint32_t client_id, const PlayerJoinRequest& payload) {
    admit_player(client_id, payload.username, payload.player_name, payload.appearance);
}

void GameLoop::handle_payload(uint32_t client_id, const EndDayOk&) {
    if (world.is_day_ending()) {
        day_end_vote.confirm(client_id);
    }
}

void GameLoop::handle_payload(uint32_t client_id, const EnableMultiplayer& /*payload*/) {
    if (!delegate.enable_multiplayer(client_id)) {
        return;
    }
    metadata.multiplayer = true;
}

JoinStatus GameLoop::validate_player_admission(const std::string& username,
                                               const std::string& player_name) const {
    if (player_name.empty() || player_name.size() > MAX_PLAYER_NAME_LENGTH) {
        return JoinStatus::INVALID_NAME;
    }
    if (world.player_count() >= config.session.max_players) {
        return JoinStatus::GAME_FULL;
    }
    if (world.has_player_name(player_name)) {
        return JoinStatus::PLAYER_NAME_TAKEN;
    }
    auto it = pending_players.find(player_name);
    if (it != pending_players.end() && !it->second.username.empty() &&
        it->second.username != username) {
        return JoinStatus::NOT_AUTHORIZED;
    }
    return JoinStatus::SUCCESS;
}

bool GameLoop::spawn_player(uint32_t client_id, const std::string& username,
                            const std::string& player_name, const PlayerAppearance& appearance) {
    auto it = pending_players.find(player_name);
    if (it == pending_players.end()) {
        return world.add_player(client_id, player_name, appearance, username);
    }

    if (!world.add_player_from_save(client_id, it->second)) {
        return false;
    }
    pending_players.erase(it);
    left_today.erase(player_name);
    return true;
}

void GameLoop::admit_player(uint32_t client_id, const std::string& username,
                            const std::string& player_name, const PlayerAppearance& appearance) {
    const JoinStatus status = validate_player_admission(username, player_name);
    if (status != JoinStatus::SUCCESS) {
        delegate.respond_join(client_id, status, "", username);
        return;
    }

    if (!spawn_player(client_id, username, player_name, appearance)) {
        delegate.respond_join(client_id, JoinStatus::GAME_FULL, "", username);
        return;
    }

    delegate.respond_join(client_id, JoinStatus::SUCCESS, player_name, username);
    send_inventory_to(client_id);
    send_community_center_status_to(client_id);
}

void GameLoop::send_inventory_to(uint32_t client_id) {
    const Player* player = world.player(client_id);
    if (player == nullptr) {
        return;
    }

    delegate.send_inventory(client_id, player->to_inventory());
}

void GameLoop::send_community_center_status_to(uint32_t client_id) {
    const CommunityCenterStatus status =
            cc_status_mapper.map(world.get_town().get_community_center());
    delegate.send_community_center_status(client_id, status);
}

void GameLoop::broadcast_community_center_status() {
    const CommunityCenterStatus status =
            cc_status_mapper.map(world.get_town().get_community_center());
    delegate.broadcast_community_center_status(status);
}
