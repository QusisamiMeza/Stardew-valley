#ifndef WORLD_H
#define WORLD_H

#include <cstdint>
#include <unordered_map>

#include "player.h"
#include "utils/position.h"
#include "../../../common/protocol/messages/move_input.h"
#include "../../../common/protocol/messages/world_snapshot.h"

// Estado del juego de una partida. Lo toca un unico thread (el GameLoop).
// El mapa mide `width` x `height` tiles y las posiciones son floats en
// unidades de tile: el centro de un jugador siempre queda en [0,width]x[0,height].
class World {
    float width;
    float height;
    std::unordered_map<uint32_t, Player> players;
    
    Position clamp(Position p) const;

public:
    World(float width, float height);

    // false si el id ya existe. El spawn fuera del mapa se clampea.
    bool add_player(uint32_t id, Position spawn);
    void remove_player(uint32_t id);

    // Ids desconocidos se ignoran.
    void apply_command(uint32_t id, const MoveInput& input);

    // Avanza a todos los jugadores; cada eje se clampea por separado, asi
    // que contra una pared el jugador se desliza.
    void update(float delta_seconds);

    // Agrega los jugadores a `out.players`.
    void fill_snapshot(WorldSnapshot& out) const;
};

#endif
