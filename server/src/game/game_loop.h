#ifndef GAME_LOOP_H
#define GAME_LOOP_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include "../../../common/game_types.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"
#include "../../../common/queue.h"
#include "../../../common/thread.h"
#include "../client_handler/incoming_command.h"
#include "persistence/game_save.h"
#include "persistence/save_repository.h"
#include "social/chat_manager.h"

#include "cheat_manager.h"
#include "game_loop_delegate.h"
#include "world.h"

// Hilo encargado de actualizar el estado del juego y procesar comandos periódicamente.
class GameLoop: public Thread {
public:
    // Inicializa el ciclo de juego con la queue de comandos, el mapa base y la interfaz para
    // eventos (GameLoopDelegate).
    GameLoop(Queue<IncomingCommand>& input_queue, Map world_map, std::string match_code,
             GameLoopDelegate& delegate, std::shared_ptr<SaveRepository> saves,
             GameSave initial_save);

    // Bucle principal de ejecución del hilo.
    virtual void run() override;

    GameLoop(const GameLoop&) = delete;
    GameLoop& operator=(const GameLoop&) = delete;

private:
    std::shared_ptr<SaveRepository> saves;
    GameSave metadata;
    std::map<std::string, PlayerSave> pending_players;

    // Procesa un comando entrante según su tipo.
    void apply(const IncomingCommand& command);

    // Aplica el comando de creación de partida.
    void apply_payload(uint32_t client_id, const CreateGame& payload);

    // Aplica el comando de unión a la partida.
    void apply_payload(uint32_t client_id, const JoinGame& payload);

    // Aplica la orden de movimiento recibida de un cliente.
    void apply_payload(uint32_t client_id, const MoveInput& payload);

    // Aplica una accion (usar herramienta, interactuar, regalar, cambiar slot).
    void apply_payload(uint32_t client_id, const Action& payload);

    // Aplica un cheat recibido de un cliente.
    void apply_payload(uint32_t client_id, const Cheat& payload);

    // Aplica la desconexión de un cliente del mundo.
    void apply_payload(uint32_t client_id, const PlayerLeft& payload);

    void apply_payload(uint32_t client_id, const ChatMessage& payload);

    void apply_payload(uint32_t client_id, const ListWorlds& payload);

    void apply_payload(uint32_t client_id, const ListGames& payload);

    void apply_payload(uint32_t client_id, const EndDayOk& payload);

    void persist_state();

    GameSave build_save() const;

    JoinStatus validate_join(const std::string& player_name, const std::string& token_hash) const;

    bool spawn_player(uint32_t client_id, const std::string& player_name,
                      const PlayerAppearance& appearance, const std::string& token_hash);

    // Valida e intenta incorporar un nuevo jugador al mundo.
    void try_join(uint32_t client_id, const std::string& player_name,
                  const PlayerAppearance& appearance, const std::string& token);

    // Le manda a un cliente su inventario. Se llama cuando cambia, no por
    // tick: es estado privado que cambia pocas veces por partida.
    void send_inventory_to(uint32_t client_id);

    Queue<IncomingCommand>& input_queue;
    std::string match_code;
    GameLoopDelegate& delegate;
    uint32_t current_tick;
    World world;
    ChatManager chat_manager;
    CheatManager cheat_manager;
};

#endif  // GAME_LOOP_H
