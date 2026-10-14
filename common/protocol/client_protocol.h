#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include "protocol.h"
#include "../socket.h"
#include <arpa/inet.h>

class ClientProtocol {
private:
    Socket& socket;

    void send_string(const std::string& str);
    std::string receive_string();

    PlayerSnapshotDTO receive_player_snapshot();
    EnemySnapshotDTO receive_enemy_snapshot();
    TileCropSnapshotDTO receive_tile_crop_snapshot();
    DroppedItemSnapshotDTO receive_dropped_item_snapshot();
    WorldObjectSnapshotDTO receive_world_object_snapshot();
    ProjectileSnapshotDTO receive_projectile_snapshot();

    // Template para deserializar cualquier vector
    template<typename T, typename Deserializer>
    std::vector<T> receive_vector(Deserializer deserializer) {
        uint16_t cnt_net;
        socket.recvall(&cnt_net, sizeof(cnt_net));
        uint16_t cnt = ntohs(cnt_net);

        std::vector<T> vec;
        vec.reserve(cnt);
        for (uint16_t i = 0; i < cnt; ++i) {
            vec.push_back(deserializer());
        }
        return vec;
    }

public:
    explicit ClientProtocol(Socket& socket);

    // Envios (c->s)

    void send_create_game(const CreateGameDTO& dto);
    void send_join_game(const JoinGameDTO& dto);
    void send_move_input(const MoveInputDTO& dto);
    void send_action(const ActionDTO& dto);
    void send_chat_message(const ChatMessageDTO& dto);
    void send_end_day_ok();

    // Recepciones (s->c)

    ServerEventType receive_event_type();
    JoinResponseDTO receive_join_response();
    WorldSnapshotDTO receive_world_snapshot();
    ChatMessageDTO receive_chat_message();

    ClientProtocol(const ClientProtocol&) = delete;
    ClientProtocol& operator=(const ClientProtocol&) = delete;
};

#endif // CLIENT_PROTOCOL_H
