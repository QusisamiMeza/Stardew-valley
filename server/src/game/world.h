#ifndef WORLD_H
#define WORLD_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "player.h"
#include "utils/position.h"
#include "../../../common/map/map.h"
#include "../../../common/game_types.h"
#include "../../../common/protocol/messages/world_snapshot.h"

// Estado del juego de una partida. Lo toca un unico thread (el GameLoop).
// Posee su Map: las posiciones son floats en unidades de tile y cada jugador
// se mueve dentro de su zona colisionando contra los tiles solidos (eje por
// eje, asi que se desliza contra las paredes). Los portales cambian la zona
// del jugador; dos portales enfrentados no se re-activan hasta que el
// jugador despeja el tile (latch), sino habria un loop de teletransporte.
class World {
public:
    explicit World(Map world_map);

    // Cambia el mapa solo si no hay jugadores adentro. Devuelve false (y no
    // toca nada) si hay gente: nadie deberia quedar parado en una zona que
    // dejo de existir.
    bool set_map(const Map& new_map);

    // Aparece en el SPAWN_POINT de la granja.
    // false si el id ya existe.
    bool add_player(uint32_t id, const std::string& name);
    void remove_player(uint32_t id);

    bool has_player(uint32_t id) const;
    bool has_player_name(const std::string& name) const;
    std::size_t player_count() const;

    // Referencia prestada (no ownership): la memoria la posee el mundo; el
    // puntero invalida si el jugador se va de la partida.
    const Player* player(uint32_t id) const;

    // Ids desconocidos se ignoran.
    void apply_command(uint32_t id, const MoveInput& input);

    // Avanza a todos los jugadores dentro de su zona resolviendo colisiones
    // contra tiles solidos; despues evalua portales.
    void update(float delta_seconds);

    // Agrega los jugadores a `out.players`.
    void fill_snapshot(WorldSnapshot& out) const;

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    // El copy borrado suprime el move implicito: se declara explicito porque
    // el World se mueve al GameLoop en el ctor del Match.
    World(World&&) = default;
    World& operator=(World&&) = default;

private:
    Map world_map;
    std::unordered_map<uint32_t, Player> players;

    // Referencia prestada: la memoria la posee world_map.
    const Zone* zone_of(const Player& player) const;
    // Aplica un movimiento contra la grilla de su zona: primero X y despues
    // Y sobre la posicion ya avanzada en X, de modo que contra una pared
    // desliza en vez de trabarse. Fuera de la grilla cuenta como solido
    // (is_solid_at), por lo que no hace falta un clamp aparte.
    void move_player(const Zone& zone, Player& player, Position target);
    // Teletransporta al jugador si piso un portal y no esta latcheado; si no
    // hay portal, libera el latch.
    void check_portal(Player& player);
    // Referencia prestada: la memoria la posee la Zone.
    const EntitySpawn* portal_at(const Zone& zone, Position pos) const;
    // Posicion (en tiles) de una coordenada del mundo. Fuera de rango se
    // devuelve un valor que is_solid_at trata como solido.
    uint16_t tile_coord(float value) const;
    // Posicion de aparicion dentro de una zona: su SPAWN_POINT, o (1, 1) si
    // la zona no declaro uno.
    Position spawn_point_in(const Zone& zone) const;
};

#endif
