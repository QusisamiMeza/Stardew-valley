#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <cstdint>

// Tipos del dominio del juego compartidos por cliente y servidor. NO son
// mensajes de red: la logica del juego (Player, World, ...) puede depender de
// ellos sin arrastrar el protocolo. Los valores de Direction coinciden con el
// wire para no tener que traducir al serializar.

enum class Direction : uint8_t {
    UP    = 0x00,
    DOWN  = 0x01,
    LEFT  = 0x02,
    RIGHT = 0x03,
    // "Sin direccion": valor fuera del wire (no se envia por red), para que el
    // dominio pueda representar un estado neutro.
    NONE  = 0xFF
};

struct MoveInput {
    float dir_x;
    float dir_y;
};

struct PlayerSnapshot {
    uint32_t player_id;
    float pos_x;
    float pos_y;
    // Zona del mapa donde esta el jugador (granja, pueblo, nivel de
    // mazmorra): el cliente la usa para dibujarlo en la escena correcta.
    uint16_t zone_id;
    uint8_t health_percent;
    uint8_t energy_percent;
    Direction direction;
    uint8_t current_action;
    uint8_t equipped_item_id;
    // El inventario queda fuera de este snapshot: es estado por jugador y creo
    // que seria mejor enviarlo aparte, ya que solo le importa al owner del
    // mismo y complicaria las cosas en el handler.
};

#endif  // GAME_TYPES_H
