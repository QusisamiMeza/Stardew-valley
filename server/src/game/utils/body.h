#ifndef BODY_H
#define BODY_H

#include <cstdint>

#include "../../../../common/game_types.h"

#include "position.h"
#include "tile_pos.h"

struct Hitbox {
    float half_width;
    float depth;

    // Default distinto de cero a proposito: una hitbox (0, 0) no colisiona
    // con nada -> bug.
    explicit Hitbox(float h = 0.3f, float d = 0.6f): half_width(h), depth(d) {}
};

/*
 Datos del 'cuerpo' de una entidad.
 Para posicion, hitbox, a donde mira
 y en qué zona está.
 Pensado para player y enemies.
*/

struct Body {
    Position pos;
    /*
     Lo que ocupa en el piso para colisiones. El ancla (pos) son los PIES:
     la caja va de (x - half_width, y - depth) a (x + half_width, y), o sea
     que cuelga HACIA ARRIBA de pos. Si no, con pos como punto suelto un
     jugador podria quedar parcialmente encima de otro o de un objeto.
    */
    Hitbox footprint;
    /* Zona del mapa donde esta parado: la gobierna el World (colisiones y
    portales la cambian). Dos cuerpos en zonas distintas nunca colisionan.
    */
    uint16_t player_zone_id;
    // Hacia donde MIRA. Solo cambia cuando hay movimiento, asi se conserva al frenar.
    Direction facing = Direction::DOWN;

    explicit Body(Position p, Hitbox f, uint16_t pz = 0):
            pos(p), footprint(f), player_zone_id(pz) {}

    bool collides_with(const Body& other) const {
        if (player_zone_id != other.player_zone_id)
            return false;

        float left = pos.x - footprint.half_width;
        float right = pos.x + footprint.half_width;
        float top = pos.y - footprint.depth;
        float bottom = pos.y;

        float o_left = other.pos.x - other.footprint.half_width;
        float o_right = other.pos.x + other.footprint.half_width;
        float o_top = other.pos.y - other.footprint.depth;
        float o_bottom = other.pos.y;

        return (left < o_right) && (right > o_left) && (top < o_bottom) && (bottom > o_top);
    }
};

// El cuerpo que ocupa una celda entera, con el ancla en los pies.
inline Body tile_body(TilePos tile, uint16_t zone_id) {
    return Body(Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 1.0f),
                Hitbox(0.5f, 1.0f), zone_id);
}

#endif
