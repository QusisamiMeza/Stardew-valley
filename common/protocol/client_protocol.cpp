#include "client_protocol.h"

#include <cstdint>
#include <string>
#include <utility>

#include <arpa/inet.h>

#include "../game_types.h"

#include "protocol_enums.h"

ClientProtocol::ClientProtocol(Socket socket): Protocol(std::move(socket)) {}

// Metodos auxiliares privados para recibir cada snapshot distinto del world

PlayerSnapshot ClientProtocol::receive_player_snapshot() {
    PlayerSnapshot player;

    uint32_t player_id_net;
    socket.recvall(&player_id_net, sizeof(player_id_net));
    player.player_id = ntohl(player_id_net);

    player.name = receive_string();
    player.appearance = receive_player_appearance();

    socket.recvall(&player.pos_x, sizeof(player.pos_x));
    socket.recvall(&player.pos_y, sizeof(player.pos_y));

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    player.zone_id = ntohs(zone_net);

    socket.recvall(&player.health_percent, sizeof(player.health_percent));
    socket.recvall(&player.energy_percent, sizeof(player.energy_percent));

    uint8_t dir_raw;
    socket.recvall(&dir_raw, sizeof(dir_raw));
    player.direction = static_cast<Direction>(dir_raw);

    socket.recvall(&player.current_action, sizeof(player.current_action));
    socket.recvall(&player.equipped_item_id, sizeof(player.equipped_item_id));

    uint32_t gold_net;
    socket.recvall(&gold_net, sizeof(gold_net));
    player.gold = ntohl(gold_net);

    uint8_t fainted_raw;
    socket.recvall(&fainted_raw, sizeof(fainted_raw));
    player.is_fainted = (fainted_raw != 0);

    return player;
}

PlayerAppearance ClientProtocol::receive_player_appearance() {
    PlayerAppearance appearance;
    socket.recvall(&appearance.hat, sizeof(appearance.hat));
    socket.recvall(&appearance.hair, sizeof(appearance.hair));
    socket.recvall(&appearance.shirt, sizeof(appearance.shirt));
    socket.recvall(&appearance.pants, sizeof(appearance.pants));
    return appearance;
}

void ClientProtocol::send_player_appearance(const PlayerAppearance& appearance) {
    socket.sendall(&appearance.hat, sizeof(appearance.hat));
    socket.sendall(&appearance.hair, sizeof(appearance.hair));
    socket.sendall(&appearance.shirt, sizeof(appearance.shirt));
    socket.sendall(&appearance.pants, sizeof(appearance.pants));
}

EnemySnapshot ClientProtocol::receive_enemy_snapshot() {
    EnemySnapshot enemy;

    uint32_t enemy_id_net;
    socket.recvall(&enemy_id_net, sizeof(enemy_id_net));
    enemy.enemy_id = ntohl(enemy_id_net);

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    enemy.zone_id = ntohs(zone_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    enemy.type = static_cast<EnemyType>(type_raw);

    socket.recvall(&enemy.pos_x, sizeof(enemy.pos_x));
    socket.recvall(&enemy.pos_y, sizeof(enemy.pos_y));
    socket.recvall(&enemy.health_percent, sizeof(enemy.health_percent));

    uint8_t dir_raw;
    socket.recvall(&dir_raw, sizeof(dir_raw));
    enemy.direction = static_cast<Direction>(dir_raw);

    uint8_t action_raw;
    socket.recvall(&action_raw, sizeof(action_raw));
    enemy.action = static_cast<EnemyAction>(action_raw);

    uint8_t state_raw;
    socket.recvall(&state_raw, sizeof(state_raw));
    enemy.state = static_cast<EnemyState>(state_raw);

    return enemy;
}

AnimalSnapshot ClientProtocol::receive_animal_snapshot() {
    AnimalSnapshot animal;

    uint32_t animal_id_net;
    socket.recvall(&animal_id_net, sizeof(animal_id_net));
    animal.animal_id = ntohl(animal_id_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    animal.type = static_cast<AnimalType>(type_raw);

    uint16_t pos_x_net;
    uint16_t pos_y_net;
    socket.recvall(&pos_x_net, sizeof(pos_x_net));
    socket.recvall(&pos_y_net, sizeof(pos_y_net));
    animal.pos_x = ntohs(pos_x_net);
    animal.pos_y = ntohs(pos_y_net);

    uint8_t ready_raw;
    socket.recvall(&ready_raw, sizeof(ready_raw));
    animal.is_ready = (ready_raw != 0);

    return animal;
}

TileCropSnapshot ClientProtocol::receive_tile_crop_snapshot() {
    TileCropSnapshot tile;

    uint16_t tile_x_net, tile_y_net;
    socket.recvall(&tile_x_net, sizeof(tile_x_net));
    socket.recvall(&tile_y_net, sizeof(tile_y_net));
    tile.tile_x = ntohs(tile_x_net);
    tile.tile_y = ntohs(tile_y_net);

    uint8_t crop_raw;
    socket.recvall(&crop_raw, sizeof(crop_raw));
    tile.crop_type = static_cast<CropType>(crop_raw);

    socket.recvall(&tile.growth_percent, sizeof(tile.growth_percent));

    uint8_t tilled_raw, watered_raw, thirsty_raw;
    socket.recvall(&tilled_raw, sizeof(tilled_raw));
    socket.recvall(&watered_raw, sizeof(watered_raw));
    socket.recvall(&thirsty_raw, sizeof(thirsty_raw));
    tile.is_tilled = (tilled_raw != 0);
    tile.is_watered = (watered_raw != 0);
    tile.needs_water = (thirsty_raw != 0);

    return tile;
}

DroppedItemSnapshot ClientProtocol::receive_dropped_item_snapshot() {
    DroppedItemSnapshot item;

    uint32_t item_id_net;
    socket.recvall(&item_id_net, sizeof(item_id_net));
    item.entity_id = ntohl(item_id_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    item.item_type = static_cast<ItemType>(type_raw);

    socket.recvall(&item.pos_x, sizeof(item.pos_x));
    socket.recvall(&item.pos_y, sizeof(item.pos_y));

    return item;
}

WorldObjectSnapshot ClientProtocol::receive_world_object_snapshot() {
    WorldObjectSnapshot obj;

    uint32_t object_id_net;
    socket.recvall(&object_id_net, sizeof(object_id_net));
    obj.object_id = ntohl(object_id_net);

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    obj.zone_id = ntohs(zone_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    obj.type = static_cast<ObjectType>(type_raw);

    uint8_t item_type_raw;
    socket.recvall(&item_type_raw, sizeof(item_type_raw));
    obj.item_type = static_cast<ItemType>(item_type_raw);

    socket.recvall(&obj.pos_x, sizeof(obj.pos_x));
    socket.recvall(&obj.pos_y, sizeof(obj.pos_y));

    return obj;
}

ProjectileSnapshot ClientProtocol::receive_projectile_snapshot() {
    ProjectileSnapshot proj;

    uint32_t projectile_id_net;
    socket.recvall(&projectile_id_net, sizeof(projectile_id_net));
    proj.projectile_id = ntohl(projectile_id_net);

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    proj.zone_id = ntohs(zone_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    proj.type = static_cast<ProjectileType>(type_raw);
    socket.recvall(&proj.pos_x, sizeof(proj.pos_x));
    socket.recvall(&proj.pos_y, sizeof(proj.pos_y));

    return proj;
}

MineralSnapshot ClientProtocol::receive_mineral_snapshot() {
    MineralSnapshot mineral;

    uint32_t rock_id_net;
    socket.recvall(&rock_id_net, sizeof(rock_id_net));
    mineral.rock_id = ntohl(rock_id_net);

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    mineral.zone_id = ntohs(zone_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    mineral.mineral_type = static_cast<ItemType>(type_raw);

    socket.recvall(&mineral.pos_x, sizeof(mineral.pos_x));
    socket.recvall(&mineral.pos_y, sizeof(mineral.pos_y));
    socket.recvall(&mineral.hits_remaining, sizeof(mineral.hits_remaining));

    return mineral;
}

TrapSnapshot ClientProtocol::receive_trap_snapshot() {
    TrapSnapshot trap;

    uint32_t trap_id_net;
    socket.recvall(&trap_id_net, sizeof(trap_id_net));
    trap.trap_id = ntohl(trap_id_net);

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    trap.zone_id = ntohs(zone_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    trap.type = static_cast<TrapType>(type_raw);

    socket.recvall(&trap.pos_x, sizeof(trap.pos_x));
    socket.recvall(&trap.pos_y, sizeof(trap.pos_y));

    uint8_t facing_raw;
    uint8_t active_raw;
    socket.recvall(&facing_raw, sizeof(facing_raw));
    socket.recvall(&active_raw, sizeof(active_raw));
    trap.facing = static_cast<Direction>(facing_raw);
    trap.active = (active_raw != 0);

    uint16_t phase_left_net;
    uint16_t phase_total_net;
    socket.recvall(&phase_left_net, sizeof(phase_left_net));
    socket.recvall(&phase_total_net, sizeof(phase_total_net));
    trap.phase_left_ms = ntohs(phase_left_net);
    trap.phase_total_ms = ntohs(phase_total_net);

    return trap;
}

InventorySlot ClientProtocol::receive_inventory_slot() {
    InventorySlot slot;

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    slot.type = static_cast<ItemType>(type_raw);

    socket.recvall(&slot.quantity, sizeof(slot.quantity));
    socket.recvall(&slot.quality, sizeof(slot.quality));

    return slot;
}

BundleItemStatus ClientProtocol::receive_bundle_item_status() {
    BundleItemStatus status;

    uint8_t item_type_raw;
    socket.recvall(&item_type_raw, sizeof(item_type_raw));
    status.item_type = static_cast<ItemType>(item_type_raw);

    uint8_t quality_raw;
    socket.recvall(&quality_raw, sizeof(quality_raw));
    status.minimum_quality = static_cast<Quality>(quality_raw);

    uint32_t required_quantity_net;
    socket.recvall(&required_quantity_net, sizeof(required_quantity_net));
    status.required_quantity = ntohl(required_quantity_net);

    uint32_t donated_quantity_net;
    socket.recvall(&donated_quantity_net, sizeof(donated_quantity_net));
    status.donated_quantity = ntohl(donated_quantity_net);

    uint32_t remaining_quantity_net;
    socket.recvall(&remaining_quantity_net, sizeof(remaining_quantity_net));
    status.remaining_quantity = ntohl(remaining_quantity_net);

    return status;
}

CombatRequirementStatus ClientProtocol::receive_combat_requirement_status() {
    CombatRequirementStatus status;

    uint8_t enemy_type_raw;
    socket.recvall(&enemy_type_raw, sizeof(enemy_type_raw));
    status.enemy_type = static_cast<EnemyType>(enemy_type_raw);

    uint8_t completed_raw;
    socket.recvall(&completed_raw, sizeof(completed_raw));
    status.is_completed = (completed_raw != 0);

    return status;
}

BundleStatus ClientProtocol::receive_bundle_status() {
    BundleStatus status;

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    status.type = static_cast<BundleType>(type_raw);

    uint8_t completed_raw;
    socket.recvall(&completed_raw, sizeof(completed_raw));
    status.is_completed = (completed_raw != 0);

    status.items =
            receive_vector<BundleItemStatus>([this]() { return receive_bundle_item_status(); });

    uint32_t required_gold_net;
    socket.recvall(&required_gold_net, sizeof(required_gold_net));
    status.required_gold = ntohl(required_gold_net);

    uint32_t donated_gold_net;
    socket.recvall(&donated_gold_net, sizeof(donated_gold_net));
    status.donated_gold = ntohl(donated_gold_net);

    uint32_t remaining_gold_net;
    socket.recvall(&remaining_gold_net, sizeof(remaining_gold_net));
    status.remaining_gold = ntohl(remaining_gold_net);

    status.combat_requirements = receive_vector<CombatRequirementStatus>(
            [this]() { return receive_combat_requirement_status(); });

    return status;
}

GameEvent ClientProtocol::receive_game_event() {
    GameEvent event;

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    event.type = static_cast<GameEventType>(type_raw);

    uint32_t actor_id_net;
    socket.recvall(&actor_id_net, sizeof(actor_id_net));
    event.actor_id = ntohl(actor_id_net);

    uint16_t zone_id_net;
    socket.recvall(&zone_id_net, sizeof(zone_id_net));
    event.zone_id = ntohs(zone_id_net);

    uint16_t tile_x_net;
    socket.recvall(&tile_x_net, sizeof(tile_x_net));
    event.tile_x = ntohs(tile_x_net);

    uint16_t tile_y_net;
    socket.recvall(&tile_y_net, sizeof(tile_y_net));
    event.tile_y = ntohs(tile_y_net);

    return event;
}

// Metodos de envio (c->s)

void ClientProtocol::send_create_game(const CreateGame& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::CREATE_GAME);
    socket.sendall(&opcode, sizeof(opcode));

    send_string(dto.username);
    send_string(dto.player_name);
    send_player_appearance(dto.appearance);
    send_string(dto.game_name);
    send_string(dto.map_name);
    uint8_t multiplayer_raw = dto.multiplayer ? 1 : 0;
    socket.sendall(&multiplayer_raw, sizeof(multiplayer_raw));
}

void ClientProtocol::send_join_game(const JoinGame& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::JOIN_GAME);
    socket.sendall(&opcode, sizeof(opcode));

    send_string(dto.username);
    send_string(dto.player_name);
    send_player_appearance(dto.appearance);
    send_string(dto.game_code);
}

void ClientProtocol::send_move_input(const MoveInput& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::MOVE_INPUT);
    socket.sendall(&opcode, sizeof(opcode));

    socket.sendall(&dto.dir_x, sizeof(dto.dir_x));
    socket.sendall(&dto.dir_y, sizeof(dto.dir_y));
}

void ClientProtocol::send_action(const Action& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::ACTION);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t action_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&action_type, sizeof(action_type));

    socket.sendall(&dto.target_x, sizeof(dto.target_x));
    socket.sendall(&dto.target_y, sizeof(dto.target_y));

    uint32_t entity_id_net = htonl(dto.target_entity_id);
    socket.sendall(&entity_id_net, sizeof(entity_id_net));

    socket.sendall(&dto.item_slot, sizeof(dto.item_slot));
}

void ClientProtocol::send_chat_message(const ChatMessage& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::CHAT);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t chat_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&chat_type, sizeof(chat_type));

    send_string(dto.sender_name);
    send_string(dto.target_name);
    send_string(dto.message);
}

void ClientProtocol::send_cheat(const Cheat& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::CHEAT);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t cheat_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&cheat_type, sizeof(cheat_type));

    uint32_t value_net = htonl(static_cast<uint32_t>(dto.value));
    socket.sendall(&value_net, sizeof(value_net));
}

void ClientProtocol::send_end_day_ok() {
    uint8_t opcode = static_cast<uint8_t>(CommandType::END_DAY_OK);
    socket.sendall(&opcode, sizeof(opcode));
}

void ClientProtocol::send_list_worlds() {
    uint8_t opcode = static_cast<uint8_t>(CommandType::LIST_WORLDS);
    socket.sendall(&opcode, sizeof(opcode));
}

void ClientProtocol::send_list_games(const std::string& username) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::LIST_GAMES);
    socket.sendall(&opcode, sizeof(opcode));
    send_string(username);
}

void ClientProtocol::send_enable_multiplayer() {
    uint8_t opcode = static_cast<uint8_t>(CommandType::ENABLE_MULTIPLAYER);
    socket.sendall(&opcode, sizeof(opcode));
}

// Metodos de recepcion (s->c)

ServerEventType ClientProtocol::receive_event_type() {
    uint8_t opcode = 0;
    socket.recvall(&opcode, sizeof(opcode));

    return static_cast<ServerEventType>(opcode);
}

JoinResponse ClientProtocol::receive_join_response() {
    JoinResponse dto;

    uint8_t status_raw;
    socket.recvall(&status_raw, sizeof(status_raw));
    dto.status = static_cast<JoinStatus>(status_raw);

    uint32_t player_id_net;
    socket.recvall(&player_id_net, sizeof(player_id_net));
    dto.assigned_player_id = ntohl(player_id_net);

    dto.game_code = receive_string();
    dto.map_name = receive_string();
    return dto;
}

ChatMessage ClientProtocol::receive_chat_message() {
    ChatMessage dto;

    uint8_t chat_type_raw;
    socket.recvall(&chat_type_raw, sizeof(chat_type_raw));
    dto.type = static_cast<ChatMessageType>(chat_type_raw);

    dto.sender_name = receive_string();
    dto.target_name = receive_string();
    dto.message = receive_string();

    return dto;
}

WorldSnapshot ClientProtocol::receive_world_snapshot() {
    WorldSnapshot dto;

    uint32_t tick_net;
    socket.recvall(&tick_net, sizeof(tick_net));
    dto.current_tick = ntohl(tick_net);

    uint16_t time_net;
    socket.recvall(&time_net, sizeof(time_net));
    dto.game_time_minutes = ntohs(time_net);

    socket.recvall(&dto.current_day, sizeof(dto.current_day));

    uint8_t day_ending_raw;
    socket.recvall(&day_ending_raw, sizeof(day_ending_raw));
    dto.is_day_ending = (day_ending_raw != 0);

    dto.players = receive_vector<PlayerSnapshot>([this]() { return receive_player_snapshot(); });
    dto.enemies = receive_vector<EnemySnapshot>([this]() { return receive_enemy_snapshot(); });
    dto.animals = receive_vector<AnimalSnapshot>([this]() { return receive_animal_snapshot(); });
    dto.modified_tiles =
            receive_vector<TileCropSnapshot>([this]() { return receive_tile_crop_snapshot(); });
    dto.dropped_items = receive_vector<DroppedItemSnapshot>(
            [this]() { return receive_dropped_item_snapshot(); });
    dto.objects = receive_vector<WorldObjectSnapshot>(
            [this]() { return receive_world_object_snapshot(); });
    dto.projectiles =
            receive_vector<ProjectileSnapshot>([this]() { return receive_projectile_snapshot(); });
    dto.minerals = receive_vector<MineralSnapshot>([this]() { return receive_mineral_snapshot(); });
    dto.traps = receive_vector<TrapSnapshot>([this]() { return receive_trap_snapshot(); });

    return dto;
}

Inventory ClientProtocol::receive_inventory() {
    Inventory dto;

    uint32_t player_id_net;
    socket.recvall(&player_id_net, sizeof(player_id_net));
    dto.player_id = ntohl(player_id_net);

    socket.recvall(&dto.equipped_slot, sizeof(dto.equipped_slot));

    dto.slots = receive_vector<InventorySlot>([this]() { return receive_inventory_slot(); });

    return dto;
}

ChestContents ClientProtocol::receive_chest_contents() {
    ChestContents dto;

    uint16_t zone_net;
    socket.recvall(&zone_net, sizeof(zone_net));
    dto.zone_id = ntohs(zone_net);

    uint16_t tile_x_net;
    socket.recvall(&tile_x_net, sizeof(tile_x_net));
    dto.tile_x = ntohs(tile_x_net);

    uint16_t tile_y_net;
    socket.recvall(&tile_y_net, sizeof(tile_y_net));
    dto.tile_y = ntohs(tile_y_net);

    dto.slots = receive_vector<InventorySlot>([this]() { return receive_inventory_slot(); });

    return dto;
}

GameEvents ClientProtocol::receive_game_events() {
    GameEvents dto;

    uint32_t tick_net;
    socket.recvall(&tick_net, sizeof(tick_net));
    dto.tick = ntohl(tick_net);

    dto.events = receive_vector<GameEvent>([this]() { return receive_game_event(); });

    return dto;
}

WorldInfo ClientProtocol::receive_world_info() {
    std::string map_id = receive_string();
    std::string display_name = receive_string();
    return WorldInfo{std::move(map_id), std::move(display_name)};
}

WorldList ClientProtocol::receive_world_list() {
    return WorldList{receive_vector<WorldInfo>([this]() { return receive_world_info(); })};
}

GameInfo ClientProtocol::receive_game_info() {
    std::string game_name = receive_string();
    std::string owner_name = receive_string();
    PlayerAppearance owner_appearance = receive_player_appearance();
    uint8_t multiplayer_raw = 0;
    socket.recvall(&multiplayer_raw, sizeof(multiplayer_raw));
    std::string player_name = receive_string();
    PlayerAppearance player_appearance = receive_player_appearance();
    return GameInfo{std::move(game_name), std::move(owner_name),  owner_appearance,
                    multiplayer_raw != 0, std::move(player_name), player_appearance};
}

GameList ClientProtocol::receive_game_list() {
    return GameList{receive_vector<GameInfo>([this]() { return receive_game_info(); })};
}

MultiplayerStatus ClientProtocol::receive_multiplayer_status() {
    MultiplayerStatus dto;
    uint8_t status_raw = 0;
    socket.recvall(&status_raw, sizeof(status_raw));
    dto.status = static_cast<JoinStatus>(status_raw);
    dto.invite_code = receive_string();
    return dto;
}

CommunityCenterStatus ClientProtocol::receive_community_center_status() {
    CommunityCenterStatus dto;

    uint8_t completed_raw;
    socket.recvall(&completed_raw, sizeof(completed_raw));
    dto.is_completed = (completed_raw != 0);

    dto.bundles = receive_vector<BundleStatus>([this]() { return receive_bundle_status(); });

    return dto;
}

bool ClientProtocol::is_connection_closed() const {
    return socket.is_stream_send_closed() || socket.is_stream_recv_closed();
}
