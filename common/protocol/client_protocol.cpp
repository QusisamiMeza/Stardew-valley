#include "client_protocol.h"
#include <arpa/inet.h>
#include <utility>
#include <cstdint>

ClientProtocol::ClientProtocol(Socket socket) : socket(std::move(socket)) {}

// Metodos auxiliares para enviar un string y recibir un string (para escribir menos codigo dsp)

void ClientProtocol::send_string(const std::string& str) {
    uint16_t len = htons(static_cast<uint16_t>(str.size()));
    socket.sendall(&len, sizeof(len));
    if (!str.empty()) {
        socket.sendall(str.data(), str.size());
    }
};

std::string ClientProtocol::receive_string() {
    uint16_t len_net;
    socket.recvall(&len_net, sizeof(len_net));
    uint16_t len = ntohs(len_net);

    std::string str(len, '\0');
    if (len > 0) {
        socket.recvall(str.data(), len);
    }

    return str;
}

// Metodos auxiliares privados para recibir cada snapshot distinto del world

PlayerSnapshotDTO ClientProtocol::receive_player_snapshot() {
    PlayerSnapshotDTO player;

    uint32_t player_id_net;
    socket.recvall(&player_id_net, sizeof(player_id_net));
    player.player_id = ntohl(player_id_net);

    socket.recvall(&player.pos_x, sizeof(player.pos_x));
    socket.recvall(&player.pos_y, sizeof(player.pos_y));
    socket.recvall(&player.health_percent, sizeof(player.health_percent));
    socket.recvall(&player.energy_percent, sizeof(player.energy_percent));

    uint8_t dir_raw;
    socket.recvall(&dir_raw, sizeof(dir_raw));
    player.direction = static_cast<Direction>(dir_raw);

    socket.recvall(&player.current_action, sizeof(player.current_action));
    socket.recvall(&player.equipped_item_id, sizeof(player.equipped_item_id));

    return player;
}

EnemySnapshotDTO ClientProtocol::receive_enemy_snapshot() {
    EnemySnapshotDTO enemy;

    uint32_t enemy_id_net;
    socket.recvall(&enemy_id_net, sizeof(enemy_id_net));
    enemy.enemy_id = ntohl(enemy_id_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    enemy.type = static_cast<EnemyType>(type_raw);

    socket.recvall(&enemy.pos_x, sizeof(enemy.pos_x));
    socket.recvall(&enemy.pos_y, sizeof(enemy.pos_y));
    socket.recvall(&enemy.health_percent, sizeof(enemy.health_percent));

    uint8_t dir_raw;
    socket.recvall(&dir_raw, sizeof(dir_raw));
    enemy.direction = static_cast<Direction>(dir_raw);

    uint8_t state_raw;
    socket.recvall(&state_raw, sizeof(state_raw));
    enemy.state = static_cast<EnemyState>(state_raw);

    return enemy;
}

TileCropSnapshotDTO ClientProtocol::receive_tile_crop_snapshot() {
    TileCropSnapshotDTO tile;

    uint16_t tile_x_net, tile_y_net;
    socket.recvall(&tile_x_net, sizeof(tile_x_net));
    socket.recvall(&tile_y_net, sizeof(tile_y_net));
    tile.tile_x = ntohs(tile_x_net);
    tile.tile_y = ntohs(tile_y_net);

    uint8_t crop_raw;
    socket.recvall(&crop_raw, sizeof(crop_raw));
    tile.crop_type = static_cast<CropType>(crop_raw);

    socket.recvall(&tile.growth_stage, sizeof(tile.growth_stage));

    uint8_t tilled_raw, watered_raw;
    socket.recvall(&tilled_raw, sizeof(tilled_raw));
    socket.recvall(&watered_raw, sizeof(watered_raw));
    tile.is_tilled = (tilled_raw != 0);
    tile.is_watered = (watered_raw != 0);

    return tile;
}

DroppedItemSnapshotDTO ClientProtocol::receive_dropped_item_snapshot() {
    DroppedItemSnapshotDTO item;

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

WorldObjectSnapshotDTO ClientProtocol::receive_world_object_snapshot() {
    WorldObjectSnapshotDTO obj;

    uint32_t object_id_net;
    socket.recvall(&object_id_net, sizeof(object_id_net));
    obj.object_id = ntohl(object_id_net);

    uint8_t type_raw;
    socket.recvall(&type_raw, sizeof(type_raw));
    obj.type = static_cast<ObjectType>(type_raw);

    socket.recvall(&obj.pos_x, sizeof(obj.pos_x));
    socket.recvall(&obj.pos_y, sizeof(obj.pos_y));

    return obj;
}

ProjectileSnapshotDTO ClientProtocol::receive_projectile_snapshot() {
    ProjectileSnapshotDTO proj;

    uint32_t projectile_id_net;
    socket.recvall(&projectile_id_net, sizeof(projectile_id_net));
    proj.projectile_id = ntohl(projectile_id_net);

    socket.recvall(&proj.type, sizeof(proj.type));
    socket.recvall(&proj.pos_x, sizeof(proj.pos_x));
    socket.recvall(&proj.pos_y, sizeof(proj.pos_y));

    return proj;
}

// Metodos de envio (c->s)

void ClientProtocol::send_create_game(const CreateGameDTO& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::CREATE_GAME);
    socket.sendall(&opcode, sizeof(opcode));

    send_string(dto.player_name);
    send_string(dto.game_name);
    send_string(dto.map_name);
};

void ClientProtocol::send_join_game(const JoinGameDTO& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::JOIN_GAME);
    socket.sendall(&opcode, sizeof(opcode));

    send_string(dto.player_name);
    send_string(dto.game_code);
};

void ClientProtocol::send_move_input(const MoveInputDTO& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::MOVE_INPUT);
    socket.sendall(&opcode, sizeof(opcode));

    socket.sendall(&dto.dir_x, sizeof(dto.dir_x));
    socket.sendall(&dto.dir_y, sizeof(dto.dir_y));
};

void ClientProtocol::send_action(const ActionDTO& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::ACTION);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t action_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&action_type, sizeof(action_type));

    socket.sendall(&dto.target_x, sizeof(dto.target_x));
    socket.sendall(&dto.target_y, sizeof(dto.target_y));

    uint32_t entity_id_net = htonl(dto.target_entity_id);
    socket.sendall(&entity_id_net, sizeof(entity_id_net));

    socket.sendall(&dto.item_slot, sizeof(dto.item_slot));
};

void ClientProtocol::send_chat_message(const ChatMessageDTO& dto) {
    uint8_t opcode = static_cast<uint8_t>(CommandType::CHAT);
    socket.sendall(&opcode, sizeof(opcode));

    uint8_t chat_type = static_cast<uint8_t>(dto.type);
    socket.sendall(&chat_type, sizeof(chat_type));

    send_string(dto.sender_name);
    send_string(dto.target_name);
    send_string(dto.message);
};

void ClientProtocol::send_end_day_ok() {
    uint8_t opcode = static_cast<uint8_t>(CommandType::END_DAY_OK);
    socket.sendall(&opcode, sizeof(opcode));   
}

// Metodos de recepcion (s->c)

ServerEventType ClientProtocol::receive_event_type() {
    uint8_t opcode;
    socket.recvall(&opcode, sizeof(opcode));

    return static_cast<ServerEventType>(opcode);
};

JoinResponseDTO ClientProtocol::receive_join_response() {
    JoinResponseDTO dto;

    uint8_t status_raw;
    socket.recvall(&status_raw, sizeof(status_raw));
    dto.status = static_cast<JoinStatus>(status_raw);

    uint32_t player_id_net;
    socket.recvall(&player_id_net, sizeof(player_id_net));
    dto.assigned_player_id = ntohl(player_id_net);

    dto.game_code = receive_string();
    return dto;
};

ChatMessageDTO ClientProtocol::receive_chat_message() {
    ChatMessageDTO dto;

    uint8_t chat_type_raw;
    socket.recvall(&chat_type_raw, sizeof(chat_type_raw));
    dto.type = static_cast<ChatMessageType>(chat_type_raw);

    dto.sender_name = receive_string();
    dto.target_name = receive_string();
    dto.message = receive_string();

    return dto;
};

WorldSnapshotDTO ClientProtocol::receive_world_snapshot() {
    WorldSnapshotDTO dto;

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

    dto.players        = receive_vector<PlayerSnapshotDTO>([this]() { return receive_player_snapshot(); });
    dto.enemies        = receive_vector<EnemySnapshotDTO>([this]() { return receive_enemy_snapshot(); });
    dto.modified_tiles = receive_vector<TileCropSnapshotDTO>([this]() { return receive_tile_crop_snapshot(); });
    dto.dropped_items  = receive_vector<DroppedItemSnapshotDTO>([this]() { return receive_dropped_item_snapshot(); });
    dto.objects        = receive_vector<WorldObjectSnapshotDTO>([this]() { return receive_world_object_snapshot(); });
    dto.projectiles    = receive_vector<ProjectileSnapshotDTO>([this]() { return receive_projectile_snapshot(); });

    return dto;
}