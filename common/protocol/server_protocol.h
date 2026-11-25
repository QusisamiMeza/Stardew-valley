#ifndef SERVER_PROTOCOL_H
#define SERVER_PROTOCOL_H

#include <arpa/inet.h>

#include "../game_types.h"

#include "messages.h"
#include "protocol.h"

class ServerProtocol: public Protocol {
private:
    void send_player_snapshot(const PlayerSnapshot& player);
    void send_player_appearance(const PlayerAppearance& appearance);
    PlayerAppearance receive_player_appearance();
    void send_enemy_snapshot(const EnemySnapshot& enemy);
    void send_animal_snapshot(const AnimalSnapshot& animal);
    void send_tile_crop_snapshot(const TileCropSnapshot& tile);
    void send_dropped_item_snapshot(const DroppedItemSnapshot& item);
    void send_world_object_snapshot(const WorldObjectSnapshot& obj);
    void send_projectile_snapshot(const ProjectileSnapshot& proj);
    void send_mineral_snapshot(const MineralSnapshot& mineral);
    void send_trap_snapshot(const TrapSnapshot& trap);
    void send_inventory_slot(const InventorySlot& slot);
    void send_bundle_item_status(const BundleItemStatus& status);
    void send_combat_requirement_status(const CombatRequirementStatus& status);
    void send_bundle_status(const BundleStatus& status);
    void send_game_event(const GameEvent& event);
    void send_world_info(const WorldInfo& info);
    void send_game_info(const GameInfo& info);

public:
    explicit ServerProtocol(Socket socket);

    // Recepciones (c->s)

    CommandType receive_command_type();
    CreateGame receive_create_game();
    JoinGame receive_join_game();
    MoveInput receive_move_input();
    Action receive_action();
    ChatMessage receive_chat_message();
    Cheat receive_cheat();
    ListGames receive_list_games();
    EnableMultiplayer receive_enable_multiplayer();

    // true si el stream de envio o de recepcion fue cerrado, ya sea por un
    // shutdown propio o porque el peer cerro la conexion.
    bool is_connection_closed() const;

    // Envios (s->c)

    void send_join_response(const JoinResponse& dto);
    void send_world_snapshot(const WorldSnapshot& dto);
    void send_chat_message(const ChatMessage& dto);
    void send_inventory(const Inventory& dto);
    void send_chest_contents(const ChestContents& dto);
    void send_game_events(const GameEvents& dto);
    void send_world_list(const WorldList& dto);
    void send_game_list(const GameList& dto);
    void send_day_ended();
    void send_game_over();
    void send_multiplayer_status(const MultiplayerStatus& dto);
    void send_community_center_status(const CommunityCenterStatus& dto);

    ServerProtocol(const ServerProtocol&) = delete;
    ServerProtocol& operator=(const ServerProtocol&) = delete;
};

#endif  // SERVER_PROTOCOL_H
