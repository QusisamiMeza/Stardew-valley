#ifndef WORLD_H
#define WORLD_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "../../../common/game_types.h"
#include "../../../common/map/map.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "utils/position.h"

#include "player.h"

// Representa el estado del mundo de una partida y gestiona el movimiento,
// colisiones y transiciones de los jugadores.
class World {
public:
    explicit World(Map world_map);

    // Reemplaza el mapa activo. Retorna false si hay jugadores presentes.
    bool set_map(const Map& new_map);

    // Agrega un jugador en el punto de aparición inicial. Retorna false si el ID ya existe.
    bool add_player(uint32_t id, const std::string& name);

    // Remueve un jugador del mundo.
    void remove_player(uint32_t id);

    // Determina si un jugador está presente por su ID.
    bool has_player(uint32_t id) const;

    // Determina si un nombre de jugador ya existe en la partida.
    bool has_player_name(const std::string& name) const;

    // Retorna la cantidad total de jugadores conectados.
    std::size_t player_count() const;

    // Retorna un puntero al jugador indicado, o nullptr si no existe.
    const Player* player(uint32_t id) const;

    // Aplica una orden de movimiento al jugador correspondiente.
    void apply_command(uint32_t id, const MoveInput& input);

    // Actualiza la posición de los jugadores, colisiones con celdas sólidas y portales.
    void update(float delta_seconds);

    // Vuelca el estado actual de los jugadores en el snapshot.
    void fill_snapshot(WorldSnapshot& out) const;

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) = default;
    World& operator=(World&&) = default;

private:
    Map world_map;
    std::unordered_map<uint32_t, Player> players;

    // Retorna la zona donde se encuentra un jugador.
    const Zone* zone_of(const Player& player) const;

    // Desplaza al jugador resolviendo colisiones por eje contra celdas sólidas
    // y contra los cuerpos de los demás jugadores.
    void move_player(const Zone& zone, Player& player, Position target);

    // Retorna true si `player` puede pararse con los pies en `feet`: ni celda
    // solida ni el cuerpo de otro jugador. Es el UNICO lugar que decide si una
    // posicion es valida: los obstaculos que vengan (enemigos, objetos, animales)
    // se agregan aca y el movimiento no se toca.
    bool can_stand_at(const Zone& zone, const Player& player, Position feet) const;

    // Retorna true si `candidate` pisa el cuerpo de algún jugador que no sea
    // `mover`. Solo compara contra los de su misma zona (lo filtra Body).
    bool hits_another_player(const Player& mover, const Body& candidate) const;

    // Evalúa e interrumpe o ejecuta la transición por portal de un jugador.
    void check_portal(Player& player);

    // Retorna el portal ubicado en una posición específica de la zona, si existe.
    const EntitySpawn* portal_at(const Zone& zone, Position pos) const;

    // Convierte una coordenada de posición en el índice de celda correspondiente.
    uint16_t tile_coord(float value) const;

    // Retorna el punto de aparición configurado para una zona.
    Position spawn_point_in(const Zone& zone) const;
};

#endif  // WORLD_H
