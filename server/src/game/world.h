#ifndef WORLD_H
#define WORLD_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../common/game_types.h"
#include "../../../common/map/map.h"
#include "../../../common/protocol/messages/action.h"
#include "../../../common/protocol/messages/chest_contents.h"
#include "../../../common/protocol/messages/world_snapshot.h"
#include "../game_config.h"
#include "dungeon/dungeon.h"
#include "farm/animal_system.h"
#include "farm/bed_system.h"
#include "farm/chest_system.h"
#include "farm/farm.h"
#include "farm/farming_system.h"
#include "farm/furniture_system.h"
#include "housing/player_wake_service.h"
#include "interaction/npc_interaction_service.h"
#include "persistence/game_save.h"
#include "tools/tool_catalog.h"
#include "town/town.h"
#include "utils/position.h"
#include "utils/rng.h"
#include "utils/tile_pos.h"

#include "game_clock.h"
#include "game_event_log.h"
#include "movement_system.h"
#include "player.h"
#include "player_registry.h"
#include "player_spawn_service.h"
#include "portal_manager.h"

// Reporte del avance de día: wrappea AnimalDayReport para que la firma de
// advance_day() sea extensible sin romper a quien la llama.
struct WorldDayReport {
    AnimalDayReport animals;
};

// Resultado del tick de update(): indica si terminó el día y qué jugadores
// cambiaron su inventario (semilla consumida de forma diferida).
struct WorldUpdateResult {
    bool day_ended = false;
    std::vector<uint32_t> inventory_changed_players;
    bool combat_bundle_updated = false;
};

// Representa el estado del mundo de una partida y gestiona el movimiento,
// colisiones y transiciones de los jugadores.
class World {
public:
    explicit World(Map world_map, GameEventLog& event_log, GameConfig game_config = {});

    // Metodos de persistencia

    bool add_player_from_save(uint32_t id, const PlayerSave& save);
    std::vector<PlayerSave> save_players() const;
    std::vector<FarmTileSave> save_farm() const;
    void restore_farm(const std::vector<FarmTileSave>& tiles);
    std::vector<AnimalSave> save_animals() const;
    void restore_animals(const std::vector<AnimalSave>& animals);
    std::vector<ChestSave> save_chests() const;
    void restore_chests(const std::vector<ChestSave>& chests);
    std::vector<FurnitureSave> save_furniture() const;
    void restore_furniture(const std::vector<FurnitureSave>& furniture);

    std::vector<BedSave> save_beds() const;
    void restore_beds(const std::vector<BedSave>& beds);
    std::vector<BundleSave> save_bundles() const;
    void restore_bundles(const std::vector<BundleSave>& bundles);

    // Restaura el estado de la partida que no vive en el mapa ni en los jugadores.
    void restore_day(uint8_t day);
    void restore_robin_page(uint8_t page);
    void restore_market_bonus_state(bool active, bool pending);

    // Reemplaza el mapa activo. Retorna false si hay jugadores presentes.
    bool set_map(const Map& new_map);

    // Agrega un jugador en el punto de aparición inicial. Retorna false si el ID ya existe.
    bool add_player(uint32_t id, const std::string& name, PlayerAppearance appearance = {},
                    std::string username = "");

    // Remueve un jugador del mundo.
    void remove_player(uint32_t id);

    // Determina si un jugador está presente por su ID.
    bool has_player(uint32_t id) const;

    // Determina si un nombre de jugador ya existe en la partida.
    bool has_player_name(const std::string& name) const;

    // Retorna el id del jugador con ese nombre, o nullopt si no existe.
    std::optional<uint32_t> player_id_by_name(const std::string& name) const;

    std::optional<ChestContents> chest_contents_for(uint32_t player_id, float target_x,
                                                    float target_y) const;

    // Retorna la cantidad total de jugadores conectados.
    std::size_t player_count() const;

    // Retorna un puntero al jugador indicado, o nullptr si no existe.
    const Player* player(uint32_t id) const;

    // Busca un NPC con el label dado dentro de la zona del jugador en el radio especificado
    const EntitySpawn* find_npc_in_reach(uint32_t player_id, const std::string& label,
                                         float reach) const;

    // Comprueba si dos jugadores estan en la misma zona y a una distancia menor o igual a reach
    bool are_players_in_reach(uint32_t player_a_id, uint32_t player_b_id, float reach) const;

    void set_player_health(uint32_t id, uint16_t amount);
    void set_player_energy(uint32_t id, uint16_t amount);
    void add_player_gold(uint32_t id, uint32_t amount);
    void remove_player_gold(uint32_t id, uint32_t amount);
    void water_all_farm();
    void feed_all_animals();
    void advance_player_dungeon_level(uint32_t client_id, int32_t levels);
    const Farm& get_farm() const;
    Farm& get_farm();
    const Dungeon& get_dungeon() const;
    Dungeon& get_dungeon();

    const Map& get_map() const;
    Map& get_map();

    Town& get_town();
    const Town& get_town() const;

    PlayerRegistry& get_players();
    const PlayerRegistry& get_players() const;

    CommunityRewardContext create_reward_context();

    void complete_bundle(BundleType type);
    void complete_all_bundles();

    // Encuentra a un NPC en el mundo
    Merchant* find_merchant(const std::string& name);

    // Encuentra al comerciante más cercano al jugador dentro del radio especificado
    Merchant* find_merchant_in_reach(uint32_t player_id, float reach);

    // Encuentra al comerciante en el tile exacto clickeado, si esta dentro del radio.
    // Devuelve nullptr si el tile no tiene NPC o esta fuera de alcance.
    Merchant* find_merchant_at(uint32_t player_id, float target_x, float target_y, float reach);

    // Indica si la celda clickeada es valida y esta dentro del radio de interaccion.
    bool is_interaction_in_reach(uint32_t player_id, float target_x, float target_y,
                                 float reach) const;

    Player* player(uint32_t id);

    // Aplica una orden de movimiento al jugador correspondiente.
    void apply_move_input(uint32_t id, const MoveInput& input);

    // Aplica una accion del jugador (usar herramienta, interactuar, regalar,
    // cambiar de slot).
    void apply_action(uint32_t id, const Action& action);

    // Actualiza el reloj, la posición de los jugadores, colisiones con celdas
    // sólidas y portales. Aplica los efectos de herramienta diferidos cuando
    // su trigger dispara. Devuelve si terminó el día y qué jugadores cambiaron
    // inventario en este tick.
    WorldUpdateResult update(float delta_seconds);

    // Estado del reloj, para el snapshot.
    uint16_t game_time_minutes() const;
    uint8_t current_day() const;
    bool is_day_ending() const;

    // Energia que cuesta ejecutar un comando de comerciante con exito.
    uint16_t merchant_command_energy_cost() const;

    // Arranca el día siguiente: vuelve el reloj a las 6:00 y suma un día.
    // Al avanzar el día, los jugadores que no estaban sobre su cama se les
    // reestablece la energía y vida a la mitad. Devuelve WorldDayReport con
    // los animales que pasaron a estar listos en este avance.
    WorldDayReport advance_day();

    // Aplica el despertar del dia nuevo a un jugador desconectado, sobre su
    // foto guardada: la misma regla de la cama que a los conectados.
    void wake_absent_player(PlayerSave& save) const;

    // Vuelca el estado actual de los jugadores en el snapshot.
    void fill_snapshot(WorldSnapshot& out) const;

    // Ni copia ni movimiento: Marnie, los managers y los systems guardan
    // referencias a partes del World, que quedarian colgando si se moviera.
    World(const World&) = delete;
    World& operator=(const World&) = delete;
    World(World&&) = delete;
    World& operator=(World&&) = delete;

private:
    Map world_map;
    GameConfig config;
    // Los surcos de la granja. Son estado de la partida, no del mapa: la
    // Zone de la granja no cambia cuando alguien ara. Se declara antes que
    // Town porque Town guarda una referencia a la Farm.
    Farm farm;
    Town town;
    Dungeon dungeon;
    GameClock clock;
    PlayerRegistry players;

    // Sistemas sin estado propio: reciben todo lo que necesitan por parametro.
    MovementSystem movement_system;
    PortalManager portal_manager;
    FarmingSystem farming_system;
    AnimalSystem animal_system;
    ChestSystem chest_system;
    FurnitureSystem furniture_system;
    BedSystem bed_system;
    PlayerWakeService player_wake_service;
    PlayerSpawnService player_spawn_service;
    NpcInteractionService npc_interaction_service;
    ToolCatalog tool_catalog;
    GameEventLog& event_log;

    // El azar de la partida, que sale de la semilla del config. Lo consume la
    // calidad de los productos al cosechar. A futuro lo usaran otros subsistemas.
    Rng rng;

    // Se activa dentro del tick si register_enemy_kill o register_skull_survived
    // reportan un cambio de estado en el bundle de combate. Se lee en update() y
    // se resetea al principio de cada tick.
    bool combat_bundle_changed = false;

    // Retorna la zona donde se encuentra un jugador.
    const Zone* zone_of(const Player& player_ref) const;

    bool all_players_unconscious() const;

    void check_skull_survival(const Player& player, uint16_t previous_zone_id);

    using ActionHandler = void (World::*)(Player&, const Action&);
    using InteractionHandler = void (World::*)(Player&, const Zone&, const Action&);

    std::map<ActionType, ActionHandler> action_handlers;
    std::map<ZoneType, InteractionHandler> interaction_handlers;

    void register_action_handlers();

    void handle_select_slot(Player& actor, const Action& action);
    void handle_use_tool_action(Player& actor, const Action& action);
    void handle_interact_action(Player& actor, const Action& action);
    void handle_give_gift_action(Player& actor, const Action& action);
    void handle_deposit_item(Player& actor, const Action& action);
    void handle_withdraw_item(Player& actor, const Action& action);

    // La celda del cofre sobre el que quiere operar el jugador, validada: que
    // este consciente, sin una accion en curso y con la celda al alcance.
    std::optional<TilePos> chest_action_tile(const Player& actor, float target_x,
                                             float target_y) const;

    void interact_in_farm(Player& actor, const Zone& zone, const Action& action);
    void interact_in_barn(Player& actor, const Zone& zone, const Action& action);
    void interact_in_dungeon(Player& actor, const Zone& zone, const Action& action);

    bool is_only_player_in_zone(uint32_t player_id, uint16_t zone_id) const;

    std::vector<const Body*> collect_obstacles() const;

    // Tabla dispatch: asocia cada tipo de herramienta con su efecto en el mundo.
    using ToolHandler = void (World::*)(Player&, const Zone&, TilePos, ItemType);

    std::map<ToolKind, ToolHandler> tool_handlers;

    void register_tool_handlers();
    // Hace que el desmayo del jugador quede registrado como PLAYER_FAINTED.
    void record_faints_of(Player& player);

    // Inicia la animación y agenda el PendingToolUse sobre la celda que pidio el
    // cliente, ya validada. No aplica nada al mundo.
    void use_tool(Player& player_ref, const Zone& zone, TilePos tile);

    // Aplica el efecto diferido al mundo. Devuelve true si cambió el inventario.
    bool apply_tool_use(Player& player_ref, const PendingToolUse& use);

    // Handlers de herramienta (uno por herramienta / grupo de semillas).
    void till_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void water_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void plant_seed(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void swing_pickaxe(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void swing_sword(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void place_chest(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void place_furniture(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
    void place_bed(Player& player_ref, const Zone& zone, TilePos tile, ItemType item);
};
#endif  // WORLD_H
