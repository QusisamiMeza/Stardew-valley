#ifndef WORLD_H
#define WORLD_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../common/game_types.h"
#include "../../../common/map/map.h"
#include "../../../common/protocol/messages/action.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../game_config.h"
#include "farm/farm.h"
#include "persistence/game_save.h"
#include "utils/position.h"
#include "utils/tile_pos.h"

#include "game_clock.h"
#include "player.h"

// Representa el estado del mundo de una partida y gestiona el movimiento,
// colisiones y transiciones de los jugadores.
class World {
public:
    explicit World(Map world_map, GameConfig game_config = {});

    bool add_restored_player(uint32_t id, const PlayerSave& save);
    std::vector<PlayerSave> save_players() const;
    std::vector<FarmTileSave> save_farm() const;
    void restore_farm(const std::vector<FarmTileSave>& tiles);

    // Reemplaza el mapa activo. Retorna false si hay jugadores presentes.
    bool set_map(const Map& new_map);

    // Agrega un jugador en el punto de aparición inicial. Retorna false si el ID ya existe.
    bool add_player(uint32_t id, const std::string& name, PlayerAppearance appearance = {},
                    std::string token_hash = "");

    // Remueve un jugador del mundo.
    void remove_player(uint32_t id);

    // Determina si un jugador está presente por su ID.
    bool has_player(uint32_t id) const;

    // Determina si un nombre de jugador ya existe en la partida.
    bool has_player_name(const std::string& name) const;

    // Retorna el id del jugador con ese nombre, o nullopt si no existe.
    std::optional<uint32_t> player_id_by_name(const std::string& name) const;

    // Retorna la cantidad total de jugadores conectados.
    std::size_t player_count() const;

    // Retorna un puntero al jugador indicado, o nullptr si no existe.
    const Player* player(uint32_t id) const;

    void set_player_health(uint32_t id, uint16_t amount);
    void set_player_energy(uint32_t id, uint16_t amount);
    void add_player_gold(uint32_t id, uint32_t amount);
    void remove_player_gold(uint32_t id, uint32_t amount);
    void water_all_farm();
    const Farm& get_farm() const;

    // Aplica una orden de movimiento al jugador correspondiente.
    void apply_command(uint32_t id, const MoveInput& input);

    // Aplica una accion del jugador (usar herramienta, interactuar, regalar,
    // cambiar de slot).
    void apply_action(uint32_t id, const Action& action);

    // Actualiza el reloj, la posición de los jugadores, colisiones con celdas
    // sólidas y portales. Devuelve true solo en el tick en que el reloj llega
    // a las 2:00: qué hacer con el fin del día lo decide quien llama.
    bool update(float delta_seconds);

    // Estado del reloj, para el snapshot.
    uint16_t game_time_minutes() const;
    uint8_t current_day() const;
    bool is_day_ending() const;

    // Arranca el día siguiente: vuelve el reloj a las 6:00 y suma un día.
    // Al avanzar el día, los jugadores que no llegaron a la cama (por ahora
    // todos porque aún no implementamos cabaña y cama) se les reestablece
    // la energía y vida a la mitad.
    void advance_day();

    // Vuelca el estado actual de los jugadores en el snapshot.
    void fill_snapshot(WorldSnapshot& out) const;

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) = default;
    World& operator=(World&&) = default;

private:
    Map world_map;
    GameConfig config;
    GameClock clock;
    std::unordered_map<uint32_t, Player> players;
    // Los surcos de la granja. Son estado de la partida, no del mapa: la
    // Zone de la granja no cambia cuando alguien ara.
    Farm farm;

    // Retorna la zona donde se encuentra un jugador.
    const Zone* zone_of(const Player& player_ref) const;

    // Desplaza al jugador resolviendo colisiones por eje contra celdas sólidas.
    // y contra los cuerpos de los demás jugadores.
    void move_player(const Zone& zone, Player& player_ref, Position target);

    // Retorna true si `player` puede pararse con los pies en `feet`: ni celda
    // solida ni el cuerpo de otro jugador. Es el lugar que decide si una
    // posicion es valida: los obstaculos que vengan (enemigos, objetos, animales)
    // se agregan aca y el movimiento no se toca.
    bool can_stand_at(const Zone& zone, const Player& player_ref, Position feet) const;

    // Retorna true si `candidate` pisa el cuerpo de algún jugador que no sea
    // `to_move`. Solo compara contra los de su misma zona (lo filtra Body).
    bool hits_another_player(const Player& to_move, const Body& candidate) const;

    // Evalúa e interrumpe o ejecuta la transición por portal de un jugador.
    void check_portal(Player& player_ref);

    // Retorna el portal ubicado en una posición específica de la zona, si existe.
    const EntitySpawn* portal_at(const Zone& zone, Position pos) const;

    // Convierte una coordenada de posición en el índice de celda correspondiente.
    uint16_t tile_coord(float value) const;

    // Planta la semilla equipada en la celda. Valida todo antes de cobrar la
    // energia y de consumir la semilla: una accion que no se hace no cuesta.
    void plant_seed(Player& player_ref, const Zone& zone, TilePos tile, CropType crop);

    // Guarda en tile la celda que tienen enfrente un jugador. Útil para regar
    // picar y etc.
    bool target_tile(const Zone& zone, const Player& player_ref, TilePos& tile) const;

    // Retorna el punto de aparición configurado para una zona.
    Position spawn_point_in(const Zone& zone) const;

    // Aplica la herramienta equipada sobre la celda que el jugador tiene
    // enfrente. Cada herramienta decide que hace con ella.
    void use_tool(Player& player_ref);

    // Ara la celda si se puede. Valida todo antes de cobrar la energia:
    // una accion que no pasa no cansa.
    void till_tile(Player& player_ref, const Zone& zone, TilePos tile);

    // Riega la celda si esta arada. Mismo criterio que till_tile: se valida
    // todo antes de cobrar.
    void water_tile(Player& player_ref, const Zone& zone, TilePos tile);
};

#endif  // WORLD_H
