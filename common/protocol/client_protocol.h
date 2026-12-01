#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <string>

#include <arpa/inet.h>

#include "../game_types.h"

#include "messages.h"
#include "protocol.h"

class ClientProtocol: public Protocol {
private:
    PlayerSnapshot receive_player_snapshot();
    PlayerAppearance receive_player_appearance();
    void send_player_appearance(const PlayerAppearance& appearance);
    EnemySnapshot receive_enemy_snapshot();
    AnimalSnapshot receive_animal_snapshot();
    TileCropSnapshot receive_tile_crop_snapshot();
    DroppedItemSnapshot receive_dropped_item_snapshot();
    WorldObjectSnapshot receive_world_object_snapshot();
    ProjectileSnapshot receive_projectile_snapshot();
    MineralSnapshot receive_mineral_snapshot();
    TrapSnapshot receive_trap_snapshot();
    InventorySlot receive_inventory_slot();
    BundleItemStatus receive_bundle_item_status();
    CombatRequirementStatus receive_combat_requirement_status();
    BundleStatus receive_bundle_status();
    GameEvent receive_game_event();
    WorldInfo receive_world_info();
    GameInfo receive_game_info();

public:
    explicit ClientProtocol(Socket socket);

    // Envios (c->s)

    void send_create_game(const CreateGame& dto);
    void send_join_game(const JoinGame& dto);
    void send_move_input(const MoveInput& dto);
    void send_action(const Action& dto);
    void send_chat_message(const ChatMessage& dto);
    void send_cheat(const Cheat& dto);
    void send_end_day_ok();
    void send_list_worlds();
    void send_list_games(const std::string& username = "");
    void send_enable_multiplayer();

    // true si el stream de envio o de recepcion fue cerrado, ya sea por un
    // shutdown propio o porque el peer cerro la conexion.
    bool is_connection_closed() const;

    // Recepciones (s->c)

    ServerEventType receive_event_type();
    JoinResponse receive_join_response();
    WorldSnapshot receive_world_snapshot();
    ChatMessage receive_chat_message();
    Inventory receive_inventory();
    ChestContents receive_chest_contents();
    GameEvents receive_game_events();
    WorldList receive_world_list();
    GameList receive_game_list();
    MultiplayerStatus receive_multiplayer_status();
    CommunityCenterStatus receive_community_center_status();

    ClientProtocol(const ClientProtocol&) = delete;
    ClientProtocol& operator=(const ClientProtocol&) = delete;
};

#endif  // CLIENT_PROTOCOL_H
