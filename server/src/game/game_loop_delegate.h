#ifndef GAME_LOOP_DELEGATE_H
#define GAME_LOOP_DELEGATE_H

#include <cstddef>
#include <cstdint>
#include <string>

#include "../../../common/protocol/messages/chat_message.h"
#include "../../../common/protocol/messages/chest_contents.h"
#include "../../../common/protocol/messages/community_center_status.h"
#include "../../../common/protocol/messages/game_events.h"
#include "../../../common/protocol/messages/inventory.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"

// Interfaz de eventos para notificar novedades del ciclo de juego a la partida.
class GameLoopDelegate {
public:
    // Notifica el nuevo estado del mundo para transmitir a los clientes.
    virtual void broadcast(const WorldSnapshot& snapshot) = 0;

    // Notifica los eventos de juego confirmados durante el tick.
    virtual void broadcast_events(const GameEvents& events) = 0;

    // Notifica el resultado del intento de ingreso de un cliente.
    virtual void respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name,
                              const std::string& username = "") = 0;

    // Envia el inventario a un cliente puntual. A diferencia de broadcast,
    // el inventario es privado de cada jugador.
    virtual void send_inventory(uint32_t client_id, const Inventory& inventory) = 0;

    virtual void send_chest_contents(uint32_t client_id, const ChestContents& contents) = 0;

    virtual void deliver_chat(uint32_t client_id, const ChatMessage& message) = 0;

    virtual void broadcast_chat(const ChatMessage& message) = 0;

    virtual void broadcast_community_center_status(const CommunityCenterStatus& status) = 0;

    virtual void send_community_center_status(uint32_t client_id,
                                              const CommunityCenterStatus& status) = 0;

    virtual bool enable_multiplayer(uint32_t client_id) = 0;

    virtual std::size_t connected_client_count() = 0;

    // Notifica la finalización del procesamiento de un tick.
    virtual void on_tick() = 0;

    virtual ~GameLoopDelegate() = default;

    GameLoopDelegate(const GameLoopDelegate&) = delete;
    GameLoopDelegate& operator=(const GameLoopDelegate&) = delete;

protected:
    GameLoopDelegate() = default;
};

#endif  // GAME_LOOP_DELEGATE_H
