#include "server_protocol.h"

#include <cstdint>
#include <utility>

#include <arpa/inet.h>

#include "../game_types.h"

ServerProtocol::ServerProtocol(Socket socket): Protocol(std::move(socket)) {}

// Metodos privados auxiliares

void ServerProtocol::send_player_appearance(const PlayerAppearance& appearance) {
    socket.sendall(&appearance.hat, sizeof(appearance.hat));
    socket.sendall(&appearance.hair, sizeof(appearance.hair));
    socket.sendall(&appearance.shirt, sizeof(appearance.shirt));
    socket.sendall(&appearance.pants, sizeof(appearance.pants));
}

PlayerAppearance ServerProtocol::receive_player_appearance() {
    PlayerAppearance appearance;
    socket.recvall(&appearance.hat, sizeof(appearance.hat));
    socket.recvall(&appearance.hair, sizeof(appearance.hair));
    socket.recvall(&appearance.shirt, sizeof(appearance.shirt));
    socket.recvall(&appearance.pants, sizeof(appearance.pants));
    return appearance;
}

void ServerProtocol::send_player_snapshot(const PlayerSnapshot& player) {
    uint32_t player_id_net = htonl(player.player_id);
    socket.sendall(&player_id_net, sizeof(player_id_net));

    send_string(player.name);
    send_player_appearance(player.appearance);

    socket.sendall(&player.pos_x, sizeof(player.pos_x));
    socket.sendall(&player.pos_y, sizeof(player.pos_y));

    uint16_t zone_net = htons(player.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    socket.sendall(&player.health_percent, sizeof(player.health_percent));
    socket.sendall(&player.energy_percent, sizeof(player.energy_percent));

    uint8_t dir = static_cast<uint8_t>(player.direction);
    socket.sendall(&dir, sizeof(dir));
    socket.sendall(&player.current_action, sizeof(player.current_action));
    socket.sendall(&player.equipped_item_id, sizeof(player.equipped_item_id));
    uint32_t gold_net = htonl(player.gold);
    socket.sendall(&gold_net, sizeof(gold_net));

    uint8_t fainted = player.is_fainted ? 1 : 0;
    socket.sendall(&fainted, sizeof(fainted));
}

void ServerProtocol::send_enemy_snapshot(const EnemySnapshot& enemy) {
    uint32_t enemy_id_net = htonl(enemy.enemy_id);
    socket.sendall(&enemy_id_net, sizeof(enemy_id_net));

    uint16_t zone_net = htons(enemy.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    uint8_t type = static_cast<uint8_t>(enemy.type);
    socket.sendall(&type, sizeof(type));

    socket.sendall(&enemy.pos_x, sizeof(enemy.pos_x));
    socket.sendall(&enemy.pos_y, sizeof(enemy.pos_y));
    socket.sendall(&enemy.health_percent, sizeof(enemy.health_percent));

    uint8_t dir = static_cast<uint8_t>(enemy.direction);
    socket.sendall(&dir, sizeof(dir));

    uint8_t action = static_cast<uint8_t>(enemy.action);
    socket.sendall(&action, sizeof(action));

    uint8_t state = static_cast<uint8_t>(enemy.state);
    socket.sendall(&state, sizeof(state));
}

void ServerProtocol::send_animal_snapshot(const AnimalSnapshot& animal) {
    uint32_t animal_id_net = htonl(animal.animal_id);
    socket.sendall(&animal_id_net, sizeof(animal_id_net));

    uint8_t type = static_cast<uint8_t>(animal.type);
    socket.sendall(&type, sizeof(type));

    uint16_t pos_x_net = htons(animal.pos_x);
    uint16_t pos_y_net = htons(animal.pos_y);
    socket.sendall(&pos_x_net, sizeof(pos_x_net));
    socket.sendall(&pos_y_net, sizeof(pos_y_net));

    uint8_t ready = animal.is_ready ? 1 : 0;
    socket.sendall(&ready, sizeof(ready));
}

void ServerProtocol::send_tile_crop_snapshot(const TileCropSnapshot& tile) {
    uint16_t tile_x_net = htons(tile.tile_x);
    uint16_t tile_y_net = htons(tile.tile_y);
    socket.sendall(&tile_x_net, sizeof(tile_x_net));
    socket.sendall(&tile_y_net, sizeof(tile_y_net));

    uint8_t crop = static_cast<uint8_t>(tile.crop_type);
    socket.sendall(&crop, sizeof(crop));

    socket.sendall(&tile.growth_percent, sizeof(tile.growth_percent));

    uint8_t tilled = tile.is_tilled ? 1 : 0;
    uint8_t watered = tile.is_watered ? 1 : 0;
    uint8_t thirsty = tile.needs_water ? 1 : 0;
    socket.sendall(&tilled, sizeof(tilled));
    socket.sendall(&watered, sizeof(watered));
    socket.sendall(&thirsty, sizeof(thirsty));
}

void ServerProtocol::send_dropped_item_snapshot(const DroppedItemSnapshot& item) {
    uint32_t item_entity_id_net = htonl(item.entity_id);
    socket.sendall(&item_entity_id_net, sizeof(item_entity_id_net));

    uint8_t type = static_cast<uint8_t>(item.item_type);
    socket.sendall(&type, sizeof(type));

    socket.sendall(&item.pos_x, sizeof(item.pos_x));
    socket.sendall(&item.pos_y, sizeof(item.pos_y));
}

void ServerProtocol::send_world_object_snapshot(const WorldObjectSnapshot& obj) {
    uint32_t object_id_net = htonl(obj.object_id);
    socket.sendall(&object_id_net, sizeof(object_id_net));

    uint16_t zone_net = htons(obj.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    uint8_t type = static_cast<uint8_t>(obj.type);
    socket.sendall(&type, sizeof(type));

    uint8_t item_type = static_cast<uint8_t>(obj.item_type);
    socket.sendall(&item_type, sizeof(item_type));

    socket.sendall(&obj.pos_x, sizeof(obj.pos_x));
    socket.sendall(&obj.pos_y, sizeof(obj.pos_y));
}

void ServerProtocol::send_projectile_snapshot(const ProjectileSnapshot& proj) {
    uint32_t projectile_id_net = htonl(proj.projectile_id);
    socket.sendall(&projectile_id_net, sizeof(projectile_id_net));

    uint16_t zone_net = htons(proj.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    uint8_t type = static_cast<uint8_t>(proj.type);
    socket.sendall(&type, sizeof(type));
    socket.sendall(&proj.pos_x, sizeof(proj.pos_x));
    socket.sendall(&proj.pos_y, sizeof(proj.pos_y));
}

void ServerProtocol::send_mineral_snapshot(const MineralSnapshot& mineral) {
    uint32_t rock_id_net = htonl(mineral.rock_id);
    socket.sendall(&rock_id_net, sizeof(rock_id_net));

    uint16_t zone_net = htons(mineral.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    uint8_t type = static_cast<uint8_t>(mineral.mineral_type);
    socket.sendall(&type, sizeof(type));

    socket.sendall(&mineral.pos_x, sizeof(mineral.pos_x));
    socket.sendall(&mineral.pos_y, sizeof(mineral.pos_y));
    socket.sendall(&mineral.hits_remaining, sizeof(mineral.hits_remaining));
}

void ServerProtocol::send_trap_snapshot(const TrapSnapshot& trap) {
    uint32_t trap_id_net = htonl(trap.trap_id);
    socket.sendall(&trap_id_net, sizeof(trap_id_net));

    uint16_t zone_net = htons(trap.zone_id);
    socket.sendall(&zone_net, sizeof(zone_net));

    uint8_t type = static_cast<uint8_t>(trap.type);
    socket.sendall(&type, sizeof(type));

    socket.sendall(&trap.pos_x, sizeof(trap.pos_x));
    socket.sendall(&trap.pos_y, sizeof(trap.pos_y));

    uint8_t facing = static_cast<uint8_t>(trap.facing);
    uint8_t active = trap.active ? 1 : 0;
    socket.sendall(&facing, sizeof(facing));
    socket.sendall(&active, sizeof(active));

    uint16_t phase_left_net = htons(trap.phase_left_ms);
    uint16_t phase_total_net = htons(trap.phase_total_ms);
    socket.sendall(&phase_left_net, sizeof(phase_left_net));
    socket.sendall(&phase_total_net, sizeof(phase_total_net));
}

void ServerProtocol::send_inventory_slot(const InventorySlot& slot) {
    uint8_t type = static_cast<uint8_t>(slot.type);
    socket.sendall(&type, sizeof(type));
    socket.sendall(&slot.quantity, sizeof(slot.quantity));
    socket.sendall(&slot.quality, sizeof(slot.quality));
}

void ServerProtocol::send_bundle_item_status(const BundleItemStatus& status) {
    uint8_t item_type_raw = static_cast<uint8_t>(status.item_type);
    socket.sendall(&item_type_raw, sizeof(item_type_raw));

    uint8_t quality_raw = static_cast<uint8_t>(status.minimum_quality);
    socket.sendall(&quality_raw, sizeof(quality_raw));

    uint32_t required_quantity_net = htonl(status.required_quantity);
    socket.sendall(&required_quantity_net, sizeof(required_quantity_net));

    uint32_t donated_quantity_net = htonl(status.donated_quantity);
    socket.sendall(&donated_quantity_net, sizeof(donated_quantity_net));

    uint32_t remaining_quantity_net = htonl(status.remaining_quantity);
    socket.sendall(&remaining_quantity_net, sizeof(remaining_quantity_net));
}

void ServerProtocol::send_combat_requirement_status(const CombatRequirementStatus& status) {
    uint8_t enemy_type_raw = static_cast<uint8_t>(status.enemy_type);
    socket.sendall(&enemy_type_raw, sizeof(enemy_type_raw));

    uint8_t completed_raw = status.is_completed ? 1 : 0;
    socket.sendall(&completed_raw, sizeof(completed_raw));
}

void ServerProtocol::send_bundle_status(const BundleStatus& status) {
    uint8_t type_raw = static_cast<uint8_t>(status.type);
    socket.sendall(&type_raw, sizeof(type_raw));

    uint8_t completed_raw = status.is_completed ? 1 : 0;
    socket.sendall(&completed_raw, sizeof(completed_raw));

    send_vector(status.items,
                [this](const BundleItemStatus& item) { send_bundle_item_status(item); });

    uint32_t required_gold_net = htonl(status.required_gold);
    socket.sendall(&required_gold_net, sizeof(required_gold_net));

    uint32_t donated_gold_net = htonl(status.donated_gold);
    socket.sendall(&donated_gold_net, sizeof(donated_gold_net));

    uint32_t remaining_gold_net = htonl(status.remaining_gold);
    socket.sendall(&remaining_gold_net, sizeof(remaining_gold_net));

    send_vector(status.combat_requirements, [this](const CombatRequirementStatus& combat) {
        send_combat_requirement_status(combat);
    });
}

void ServerProtocol::send_game_event(const GameEvent& event) {
    uint8_t type = static_cast<uint8_t>(event.type);
    socket.sendall(&type, sizeof(type));

    uint32_t actor_id_net = htonl(event.actor_id);
    socket.sendall(&actor_id_net, sizeof(actor_id_net));

    uint16_t zone_id_net = htons(event.zone_id);
    socket.sendall(&zone_id_net, sizeof(zone_id_net));

    uint16_t tile_x_net = htons(event.tile_x);
    socket.sendall(&tile_x_net, sizeof(tile_x_net));

    uint16_t tile_y_net = htons(event.tile_y);
    socket.sendall(&tile_y_net, sizeof(tile_y_net));
}

// Metodos de recepciones (c->s)

CommandType ServerProtocol::receive_command_type() {
    uint8_t opcode;
    socket.recvall(&opcode, sizeof(opcode));
    return static_cast<CommandType>(opcode);
}

bool ServerProtocol::is_connection_closed() const {
    return socket.is_stream_send_closed() || socket.is_stream_recv_closed();
}

CreateGame ServerProtocol::receive_create_game() {
    CreateGame dto;
    dto.username = receive_string();
    dto.player_name = receive_string();
    dto.appearance = receive_player_appearance();
    dto.game_name = receive_string();
    dto.map_name = receive_string();
    uint8_t multiplayer_raw = 0;
    socket.recvall(&multiplayer_raw, sizeof(multiplayer_raw));
    dto.multiplayer = multiplayer_raw != 0;
    return dto;
}

JoinGame ServerProtocol::receive_join_game() {
    JoinGame dto;
    dto.username = receive_string();
    dto.player_name = receive_string();
    dto.appearance = receive_player_appearance();
    dto.game_code = receive_string();
    return dto;
}

ListGames ServerProtocol::receive_list_games() {
    ListGames dto;
    dto.username = receive_string();
    return dto;
}

MoveInput ServerProtocol::receive_move_input() {
    MoveInput dto;
    socket.recvall(&dto.dir_x, sizeof(dto.dir_x));
    socket.recvall(&dto.dir_y, sizeof(dto.dir_y));
    return dto;
}

Action ServerProtocol::receive_action() {
    Action dto;

    uint8_t action_raw;
    socket.recvall(&action_raw, sizeof(action_raw));
    dto.type = static_cast<ActionType>(action_raw);

    socket.recvall(&dto.target_x, sizeof(dto.target_x));
    socket.recvall(&dto.target_y, sizeof(dto.target_y));

    uint32_t entity_id_net;
    socket.recvall(&entity_id_net, sizeof(entity_id_net));
    dto.target_entity_id = ntohl(entity_id_net);

    socket.recvall(&dto.item_slot, sizeof(dto.item_slot));
    return dto;
}

ChatMessage ServerProtocol::receive_chat_message() {
    ChatMessage dto;

    uint8_t chat_type_raw;
    socket.recvall(&chat_type_raw, sizeof(chat_type_raw));
    dto.type = static_cast<ChatMessageType>(chat_type_raw);

    dto.sender_name = receive_string();
    dto.target_name = receive_string();
    dto.message = receive_string();
    return dto;
}

Cheat ServerProtocol::receive_cheat() {
    Cheat dto;

    uint8_t cheat_type_raw;
    socket.recvall(&cheat_type_raw, sizeof(cheat_type_raw));
    dto.type = static_cast<CheatType>(cheat_type_raw);

    uint32_t value_net;
    socket.recvall(&value_net, sizeof(value_net));
    dto.value = static_cast<int32_t>(ntohl(value_net));
    return dto;
}

EnableMultiplayer ServerProtocol::receive_enable_multiplayer() { return EnableMultiplayer{}; }

// Metodos para envios (s->c)

void ServerProtocol::send_join_response(const JoinResponse& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::JOIN_RESPONSE);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t status_raw = static_cast<uint8_t>(dto.status);
    socket.sendall(&status_raw, sizeof(status_raw));

    uint32_t player_id_net = htonl(dto.assigned_player_id);
    socket.sendall(&player_id_net, sizeof(player_id_net));

    send_string(dto.game_code);
    send_string(dto.map_name);
}

void ServerProtocol::send_world_snapshot(const WorldSnapshot& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::WORLD_SNAPSHOT);
    socket.sendall(&opcode, sizeof(opcode));

    uint32_t tick_net = htonl(dto.current_tick);
    uint16_t time_net = htons(dto.game_time_minutes);
    socket.sendall(&tick_net, sizeof(tick_net));
    socket.sendall(&time_net, sizeof(time_net));
    socket.sendall(&dto.current_day, sizeof(dto.current_day));

    uint8_t day_ending = dto.is_day_ending ? 1 : 0;
    socket.sendall(&day_ending, sizeof(day_ending));

    send_vector(dto.players,
                [this](const PlayerSnapshot& player) { send_player_snapshot(player); });
    send_vector(dto.enemies, [this](const EnemySnapshot& enemy) { send_enemy_snapshot(enemy); });
    send_vector(dto.animals,
                [this](const AnimalSnapshot& animal) { send_animal_snapshot(animal); });
    send_vector(dto.modified_tiles,
                [this](const TileCropSnapshot& tile) { send_tile_crop_snapshot(tile); });
    send_vector(dto.dropped_items,
                [this](const DroppedItemSnapshot& item) { send_dropped_item_snapshot(item); });
    send_vector(dto.objects,
                [this](const WorldObjectSnapshot& object) { send_world_object_snapshot(object); });
    send_vector(dto.projectiles, [this](const ProjectileSnapshot& projectile) {
        send_projectile_snapshot(projectile);
    });
    send_vector(dto.minerals,
                [this](const MineralSnapshot& mineral) { send_mineral_snapshot(mineral); });
    send_vector(dto.traps, [this](const TrapSnapshot& trap) { send_trap_snapshot(trap); });
}

void ServerProtocol::send_chat_message(const ChatMessage& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::CHAT_BROADCAST);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t chat_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&chat_type, sizeof(chat_type));

    send_string(dto.sender_name);
    send_string(dto.target_name);
    send_string(dto.message);
}

void ServerProtocol::send_inventory(const Inventory& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::INVENTORY_UPDATE);
    socket.sendall(&opcode, sizeof(opcode));

    uint32_t player_id_net = htonl(dto.player_id);
    socket.sendall(&player_id_net, sizeof(player_id_net));

    socket.sendall(&dto.equipped_slot, sizeof(dto.equipped_slot));

    send_vector(dto.slots, [this](const InventorySlot& slot) { send_inventory_slot(slot); });
}

void ServerProtocol::send_chest_contents(const ChestContents& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::CHEST_CONTENTS);
    socket.sendall(&opcode, sizeof(opcode));

    uint16_t zone_net = htons(dto.zone_id);
    uint16_t tile_x_net = htons(dto.tile_x);
    uint16_t tile_y_net = htons(dto.tile_y);
    socket.sendall(&zone_net, sizeof(zone_net));
    socket.sendall(&tile_x_net, sizeof(tile_x_net));
    socket.sendall(&tile_y_net, sizeof(tile_y_net));

    send_vector(dto.slots, [this](const InventorySlot& slot) { send_inventory_slot(slot); });
}

void ServerProtocol::send_game_events(const GameEvents& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::GAME_EVENTS);
    socket.sendall(&opcode, sizeof(opcode));

    uint32_t tick_net = htonl(dto.tick);
    socket.sendall(&tick_net, sizeof(tick_net));

    send_vector(dto.events, [this](const GameEvent& event) { send_game_event(event); });
}

void ServerProtocol::send_world_info(const WorldInfo& info) {
    send_string(info.map_id);
    send_string(info.display_name);
}

void ServerProtocol::send_world_list(const WorldList& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::WORLD_LIST);
    socket.sendall(&opcode, sizeof(opcode));
    send_vector(dto.worlds, [this](const WorldInfo& w) { send_world_info(w); });
}

void ServerProtocol::send_game_info(const GameInfo& info) {
    send_string(info.game_name);
    send_string(info.owner_name);
    send_player_appearance(info.owner_appearance);
    uint8_t mp_raw = info.multiplayer ? 1 : 0;
    socket.sendall(&mp_raw, sizeof(mp_raw));
    send_string(info.player_name);
    send_player_appearance(info.player_appearance);
}

void ServerProtocol::send_game_list(const GameList& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::GAME_LIST);
    socket.sendall(&opcode, sizeof(opcode));
    send_vector(dto.games, [this](const GameInfo& g) { send_game_info(g); });
}

void ServerProtocol::send_day_ended() {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::DAY_ENDED);
    socket.sendall(&opcode, sizeof(opcode));
}

void ServerProtocol::send_game_over() {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::GAME_OVER);
    socket.sendall(&opcode, sizeof(opcode));
}

void ServerProtocol::send_multiplayer_status(const MultiplayerStatus& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::MULTIPLAYER_STATUS);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t status_raw = static_cast<uint8_t>(dto.status);
    socket.sendall(&status_raw, sizeof(status_raw));

    send_string(dto.invite_code);
}

void ServerProtocol::send_community_center_status(const CommunityCenterStatus& dto) {
    uint8_t opcode = static_cast<uint8_t>(ServerEventType::COMMUNITY_CENTER_STATUS);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t completed_raw = dto.is_completed ? 1 : 0;
    socket.sendall(&completed_raw, sizeof(completed_raw));

    send_vector(dto.bundles, [this](const BundleStatus& bundle) { send_bundle_status(bundle); });
}
