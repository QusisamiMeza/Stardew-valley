#ifndef PLAYER_H
#define PLAYER_H

#include <cstdint>
#include "utils/position.h"
//TODO: quitar todos estos includes que incluyen a los protocolos
// que nada tendrían que ver con la lógica del juego
#include "../../../common/protocol/messages/move_input.h"
#include "../../../common/protocol/messages/player_snapshot.h"
#include "../../../common/protocol/protocol_enums.h"

class Player {
    uint32_t id;
    Position pos;
    // Hacia donde se mueve AHORA. (0, 0) significa quieto.
    Position move_dir = Position(0.0f, 0.0f);
    // Hacia donde MIRA. Solo cambia cuando hay movimiento, asi se conserva al frenar.
    Direction facing = Direction::DOWN;
    float speed = 3.5f;  // tiles por segundo

    bool is_moving() const;
    
public:
    Player(uint32_t id, Position start);

    // Cada eje se reduce a su signo (-1, 0 o 1), asi que se permiten diagonales
    // y el modulo que mande el cliente se ignora: no puede acelerarse mandando
    // {1000, 0}. (0, 0) frena. Un valor no numerico (NaN) cuenta como 0 en ese eje.
    void set_move_input(const MoveInput& input);

    // Posicion a la que llegaria tras `delta_seconds` sin considerar limites.
    // La direccion se normaliza, asi que en diagonal no se va mas rapido.
    Position next_position(float delta_seconds) const;

    void set_position(Position new_pos);

    PlayerSnapshot to_snapshot() const;
};

#endif
