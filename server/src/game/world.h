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
#include "farm/animal_system.h"
#include "farm/farm.h"
#include "farm/farming_system.h"
#include "persistence/game_save.h"
#include "town/town.h"
#include "utils/position.h"
#include "utils/tile_pos.h"

#include "game_clock.h"
#include "movement_system.h"
#include "player.h"
#include "player_registry.h"
#include "portal_manager.h"

// Representa el estado del mundo de una partida y gestiona el movimiento,
// colisiones y transiciones de los jugadores.
class World {
public:
    explicit World(Map world_map, GameConfig game_config = {});

    // Metodos de persistencia

    bool add_player_from_save(uint32_t id, const PlayerSave& save);
    std::vector<PlayerSave> save_players() const;
    std::vector<FarmTileSave> save_farm() const;
    void restore_farm(const std::vector<FarmTileSave>& tiles);
    std::vector<AnimalSave> save_animals() const;
    void restore_animals(const std::vector<AnimalSave>& animals);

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

    // Busca un NPC con el label dado dentro de la zona del jugador en el radio especificado
    const EntitySpawn* find_npc_in_reach(uint32_t player_id, const std::string& label,
                                         float reach) const;

    void set_player_health(uint32_t id, uint16_t amount);
    void set_player_energy(uint32_t id, uint16_t amount);
    void add_player_gold(uint32_t id, uint32_t amount);
    void remove_player_gold(uint32_t id, uint32_t amount);
    void water_all_farm();
    const Farm& get_farm() const;

    // Encuentra a un NPC en el mundo
    Merchant* find_merchant(const std::string& name);

    Player* player(uint32_t id);

    // Aplica una orden de movimiento al jugador correspondiente.
    void apply_move_input(uint32_t id, const MoveInput& input);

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
    // la energía y vida a la mitad. Devuelve qué animales quedaron listos.
    AnimalDayReport advance_day();

    // Vuelca el estado actual de los jugadores en el snapshot.
    void fill_snapshot(WorldSnapshot& out) const;

    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) = default;
    World& operator=(World&&) = default;

private:
    Map world_map;
    GameConfig config;
    // Los surcos de la granja. Son estado de la partida, no del mapa: la
    // Zone de la granja no cambia cuando alguien ara. Se declara antes que
    // Town porque Town guarda una referencia a la Farm.
    Farm farm;
    Town town;
    GameClock clock;
    PlayerRegistry players;

    // Sistemas sin estado propio: reciben todo lo que necesitan por parametro.
    MovementSystem movement_system;
    PortalManager portal_manager;
    FarmingSystem farming_system;
    AnimalSystem animal_system;

    // Retorna la zona donde se encuentra un jugador.
    const Zone* zone_of(const Player& player_ref) const;

    // Retorna el punto de aparición configurado para una zona.
    Position spawn_point_in(const Zone& zone) const;

    // Accion visible que dispara un item al usarse. `std::nullopt` si el item
    // no produce ninguna (minerales, productos animales, etc).
    std::optional<PlayerAction> action_for_item(ItemType type) const;

    // Aplica la herramienta equipada sobre la celda que el jugador tiene
    // enfrente. Cada herramienta decide que hace con ella.
    void use_tool(Player& player_ref);
};

#endif  // WORLD_H
