#ifndef GAME_LOOP_DELEGATE_H
#define GAME_LOOP_DELEGATE_H

#include <cstdint>
#include <string>

#include "../../../common/protocol/messages/world_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"

// Contrato del GameLoop con su owner (Match): el loop es el unico que toca el
// World, asi que le delega las tres acciones que dependen del estado de la
// partida. 
class GameLoopDelegate {
public:
    // Entrega el snapshot del tick a los clientes unidos.
    virtual void broadcast(const WorldSnapshot& snapshot) = 0;
    // Resultado del ingreso a la partida de un cliente (SUCCESS, GAME_FULL, ...).
    // `player_name` solo es valido cuando status == SUCCESS: el Match lo usa
    // para mantener su espejo de nombres.
    virtual void respond_join(uint32_t client_id, JoinStatus status, const std::string& player_name) = 0;
    // Se ejecuta en cada tick del game_loop (haya o no comandos).
    virtual void on_tick() = 0;

    virtual ~GameLoopDelegate() = default;

    GameLoopDelegate(const GameLoopDelegate&) = delete;
    GameLoopDelegate& operator=(const GameLoopDelegate&) = delete;

protected:
    GameLoopDelegate() = default;
};

#endif  // GAME_LOOP_DELEGATE_H
