#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/queue.h"
#include "../../../common/thread.h"
#include "../client_handler/game_command.h"
#include "../game_config.h"
#include "persistence/game_save.h"
#include "persistence/match_persistence_manager.h"
#include "persistence/save_repository.h"
#include "social/chat_manager.h"
#include "social/gift_manager.h"
#include "victory/chat_victory_notifier.h"
#include "victory/victory_manager.h"

#include "cheat_manager.h"
#include "game_event_log.h"
#include "game_loop_delegate.h"
#include "town/community_center_status_mapper.h"
#include "world.h"

// Hilo encargado de actualizar el estado del juego y procesar comandos periódicamente.
class GameLoop: public Thread {
public:
    // Inicializa el ciclo de juego con la queue de comandos, el mapa base y la interfaz para
    // eventos (GameLoopDelegate).
    GameLoop(Queue<GameCommand>& input_queue, Map world_map, std::string match_code,
             GameLoopDelegate& delegate, std::shared_ptr<SaveRepository> saves,
             GameSave initial_save, GameConfig game_config = {});

    // Bucle principal de ejecución del hilo.
    virtual void run() override;

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;

private:
    MatchPersistenceManager persistence;
    GameSave metadata;
    std::map<std::string, PlayerSave> pending_players;
    GameConfig config;

    // Despacha un comando entrante según su tipo.
    void dispatch_command(const GameCommand& command);

    // Incorpora al mundo un jugador que el lobby ya reservó.
    void handle_payload(uint32_t client_id, const PlayerJoinRequest& payload);

    // Aplica la orden de movimiento recibida de un cliente.
    void handle_payload(uint32_t client_id, const MoveInput& payload);

    // Aplica una accion (usar herramienta, interactuar, regalar, cambiar slot).
    void handle_payload(uint32_t client_id, const Action& payload);

    // Aplica un cheat recibido de un cliente.
    void handle_payload(uint32_t client_id, const Cheat& payload);

    // Aplica la desconexión de un cliente del mundo.
    void handle_payload(uint32_t client_id, const PlayerLeft& payload);

    void handle_payload(uint32_t client_id, const ChatMessage& payload);

    void handle_payload(uint32_t client_id, const EndDayOk& payload);

    void handle_payload(uint32_t client_id, const EnableMultiplayer& payload);

    JoinStatus validate_player_admission(const std::string& username,
                                         const std::string& player_name) const;

    bool spawn_player(uint32_t client_id, const std::string& username,
                      const std::string& player_name, const PlayerAppearance& appearance);

    // Valida e intenta incorporar un nuevo jugador al mundo.
    void admit_player(uint32_t client_id, const std::string& username,
                      const std::string& player_name, const PlayerAppearance& appearance);

    // Si el jugador está al alcance del NPC clickeado, le entrega su saludo.
    // Si el tile está fuera de alcance, envía un aviso al jugador.
    void try_greet_merchant(uint32_t client_id, float target_x, float target_y);

    // Le manda a un cliente su inventario. Se llama cuando cambia, no por
    // tick: es estado privado que cambia pocas veces por partida.
    void send_inventory_to(uint32_t client_id);

    void send_chest_contents_to(uint32_t client_id, float target_x, float target_y);

    // Tras depositar o retirar, manda el contenido actualizado a todos los
    // jugadores que esten en la misma zona del cofre.
    void broadcast_chest_contents_to_zone(uint32_t client_id, float target_x, float target_y);

    // Envia los eventos registrados durante el tick, si hubo alguno.
    void broadcast_events();

    // Serializa el estado del centro comunitario y lo envia a un cliente.
    void send_community_center_status_to(uint32_t client_id);

    // Serializa el estado del centro comunitario y lo difunde a todos los jugadores.
    void broadcast_community_center_status();

    Queue<GameCommand>& input_queue;
    std::string match_code;
    GameLoopDelegate& delegate;
    uint32_t current_tick;
    GameEventLog event_log;
    World world;
    CommunityCenterStatusMapper cc_status_mapper;
    ChatManager chat_manager;
    CheatManager cheat_manager;
    GiftManager gift_manager;
    ChatVictoryNotifier victory_notifier;
    VictoryManager victory_manager;
};

#endif  // GAME_LOOP_H
