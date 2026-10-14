#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include "protocol.h"
#include "../socket.h"
#include <arpa/inet.h>

class ServerProtocol {
private:
    Socket& socket;

    void send_string(const std::string& str);
    std::string receive_string();

    // Template para serializar cualquier vector
    template<typename T, typename Serializer>
    void send_vector(const std::vector<T>& vec, Serializer serializer) {
        uint16_t cnt_net = htons(static_cast<uint16_t>(vec.size()));
        socket.sendall(&cnt_net, sizeof(cnt_net));
        for (const auto& item : vec) {
            serializer(item);
        }
    }

    void send_player_snapshot(const PlayerSnapshotDTO& player);
    void send_enemy_snapshot(const EnemySnapshotDTO& enemy);
    void send_tile_crop_snapshot(const TileCropSnapshotDTO& tile);
    void send_dropped_item_snapshot(const DroppedItemSnapshotDTO& item);
    void send_world_object_snapshot(const WorldObjectSnapshotDTO& obj);
    void send_projectile_snapshot(const ProjectileSnapshotDTO& proj);

public:
    explicit ServerProtocol(Socket& socket);

    // Recepciones (c->s)

    CommandType receive_command_type();
    CreateGameDTO receive_create_game();
    JoinGameDTO receive_join_game();
    MoveInputDTO receive_move_input();
    ActionDTO receive_action();
    ChatMessageDTO receive_chat_message();

    // Envios (s->c)

    void send_join_response(const JoinResponseDTO& dto);
    void send_world_snapshot(const WorldSnapshotDTO& dto);
    void send_chat_message(const ChatMessageDTO& dto);
    void send_day_ended();
    void send_game_over();
    ServerProtocol(const ServerProtocol&) = delete;
    ServerProtocol& operator=(const ServerProtocol&) = delete;
};

#endif // SERVER_PROTOCOL_H
